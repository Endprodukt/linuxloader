#include "nvEmulation.hpp"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include <functional>
#include <map>
#include <string>
#include <vector>

#include "../config/config.h"
#include "../log/log.h"

extern "C" int gGrp;

#define MAX_STAGES 8
#define MAX_UNITS 4
#define VP_PARAMETERS 96
#define VP_TRACKS (VP_PARAMETERS / 4)
#define VP_REGISTERS 12

// The fragment program's environment: the constant colours 0 and 1, then each stage's own pair
#define FP_STAGE_CONSTANTS 2
#define FP_PARAMETERS (FP_STAGE_CONSTANTS + 2 * MAX_STAGES)

bool nvEmulated()
{
    static int emulated = -1;
    if (emulated < 0)
    {
        if (gGrp != GROUP_GAELCO || !glad_glGetString) // another game, or no context yet
            return false;
        // LL_NV_EMULATION=1: also where the driver has the extensions, to compare the pictures on an NVIDIA card
        const char *forced = getenv("LL_NV_EMULATION");
        bool missing = !GLAD_GL_NV_register_combiners || !GLAD_GL_NV_vertex_program || (forced && forced[0] == '1');
        emulated = missing && GLAD_GL_ARB_fragment_program && GLAD_GL_ARB_vertex_program;
        if (emulated)
            log_info("NVIDIA's register combiners and vertex programs: translated to ARB programs");
        else if (missing)
            log_warn("Neither NVIDIA's register combiners nor ARB programs in this driver: the game's picture will be wrong");
    }
    return emulated != 0;
}

// --- The state

struct Input
{
    GLenum input, mapping, usage;
};

struct Portion
{
    Input in[4]; // A to D
    GLenum ab, cd, sum, scale, bias;
    GLint abDot, cdDot, mux;
};

// All that the fragment program's text depends on (compared whole: no padding)
struct CombinerState
{
    Portion stage[MAX_STAGES][2]; // RGB, alpha
    Input final[7];               // A to G
    GLint stages;
    GLint sumClamp;
    GLint stageConstants;
    GLint fog, fogMode;
    GLenum texture[MAX_UNITS]; // the target enabled, 0 for none
};

struct Track
{
    GLenum matrix, transform;
};

struct VertexVariant
{
    Track tracks[VP_TRACKS];
    GLuint id;
};

struct VertexProgram
{
    std::string text;
    std::vector<VertexVariant> variants; // one for each set of tracked matrices it was drawn with
};

static CombinerState s_combiner;
static bool s_combinersOn = false, s_combinerDirty = true, s_constantsDirty = true;
static GLfloat s_constants[FP_PARAMETERS][4];
static std::vector<std::pair<CombinerState, GLuint>> s_fragmentPrograms;
static unsigned s_textures[MAX_UNITS]; // the targets enabled on each unit, a bit each
static bool s_generate[MAX_UNITS][4];  // the texture coordinates generated, S, T, R and Q
static int s_unit = 0;

static std::map<GLuint, VertexProgram> s_vertexPrograms;
static GLuint s_nextProgram = 1, s_vertexProgram = 0;
static GLuint s_vertexBound = 0; // in the driver, 0 when not known
static bool s_vertexOn = false, s_vertexDirty = true;
static Track s_tracks[VP_TRACKS];

static const GLenum s_targets[] = {GL_TEXTURE_1D, GL_TEXTURE_2D, GL_TEXTURE_RECTANGLE, GL_TEXTURE_3D, GL_TEXTURE_CUBE_MAP};
#define TARGETS (sizeof(s_targets) / sizeof(s_targets[0])) // the last one enabled wins

// The extension's initial state
static void initState()
{
    static bool done = false;
    if (done)
        return;
    done = true;
    memset(&s_combiner, 0, sizeof(s_combiner));
    for (int s = 0; s < MAX_STAGES; s++)
        for (int p = 0; p < 2; p++)
        {
            Portion &portion = s_combiner.stage[s][p];
            for (int i = 0; i < 4; i++)
                portion.in[i] = {GL_ZERO, GL_UNSIGNED_IDENTITY_NV, (GLenum)(p ? GL_ALPHA : GL_RGB)};
            portion.in[0].input = GL_PRIMARY_COLOR_NV;
            portion.in[1].mapping = GL_UNSIGNED_INVERT_NV;
            portion.ab = portion.cd = GL_DISCARD_NV;
            portion.sum = GL_SPARE0_NV;
        }
    for (int i = 0; i < 7; i++)
        s_combiner.final[i] = {GL_ZERO, GL_UNSIGNED_IDENTITY_NV, GL_RGB};
    s_combiner.final[0] = {GL_FOG, GL_UNSIGNED_IDENTITY_NV, GL_ALPHA};
    s_combiner.final[1].input = GL_SPARE0_PLUS_SECONDARY_COLOR_NV;
    s_combiner.final[2].input = GL_FOG;
    s_combiner.final[6] = {GL_SPARE0_NV, GL_UNSIGNED_IDENTITY_NV, GL_ALPHA};
    s_combiner.stages = 1;
    s_combiner.sumClamp = 1;
    s_combiner.fogMode = GL_EXP;
}

// --- The display lists

typedef std::vector<std::function<void()>> Calls;
static std::map<GLuint, Calls> s_lists;
static GLuint s_compiling = 0;
static bool s_executing = true;

static void run(const std::function<void()> &call)
{
    initState();
    if (s_compiling)
        s_lists[s_compiling].push_back(call);
    if (!s_compiling || s_executing)
        call();
}

void nvNewList(GLuint list, GLenum mode)
{
    s_compiling = list;
    s_executing = mode == GL_COMPILE_AND_EXECUTE;
    s_lists[list].clear();
}

void nvEndList()
{
    s_compiling = 0;
}

void nvCallList(GLuint list)
{
    auto found = s_lists.find(list);
    if (found == s_lists.end() || s_compiling == list)
        return;
    for (const auto &call : found->second)
        run(call);
}

void nvDeleteLists(GLuint list, GLsizei range)
{
    for (GLsizei i = 0; i < range; i++)
        s_lists.erase(list + i);
}

// --- The game's calls

template <typename T> static void change(T &value, T wanted, bool &dirty)
{
    if (value == wanted)
        return;
    value = wanted;
    dirty = true;
}

static void changeInput(Input &in, GLenum input, GLenum mapping, GLenum usage)
{
    change(in.input, input, s_combinerDirty);
    change(in.mapping, mapping, s_combinerDirty);
    change(in.usage, usage, s_combinerDirty);
}

void nvCombinerInput(GLenum stage, GLenum portion, GLenum variable, GLenum input, GLenum mapping, GLenum usage)
{
    GLuint s = stage - GL_COMBINER0_NV, v = variable - GL_VARIABLE_A_NV;
    if (s < MAX_STAGES && v < 4)
        run([=] { changeInput(s_combiner.stage[s][portion == GL_ALPHA].in[v], input, mapping, usage); });
}

void nvCombinerOutput(GLenum stage, GLenum portion, GLenum ab, GLenum cd, GLenum sum, GLenum scale, GLenum bias, bool abDot, bool cdDot,
                      bool muxSum)
{
    GLuint s = stage - GL_COMBINER0_NV;
    if (s >= MAX_STAGES)
        return;
    run([=] {
        Portion &p = s_combiner.stage[s][portion == GL_ALPHA];
        change(p.ab, ab, s_combinerDirty);
        change(p.cd, cd, s_combinerDirty);
        change(p.sum, sum, s_combinerDirty);
        change(p.scale, scale, s_combinerDirty);
        change(p.bias, bias, s_combinerDirty);
        change(p.abDot, (GLint)abDot, s_combinerDirty);
        change(p.cdDot, (GLint)cdDot, s_combinerDirty);
        change(p.mux, (GLint)muxSum, s_combinerDirty);
    });
}

static void changeConstant(int index, const GLfloat *params)
{
    std::vector<GLfloat> v(params, params + 4);
    for (GLfloat &value : v)
        value = value < 0.0f ? 0.0f : value > 1.0f ? 1.0f : value;
    run([=] {
        if (memcmp(s_constants[index], v.data(), sizeof(s_constants[index])) == 0)
            return;
        memcpy(s_constants[index], v.data(), sizeof(s_constants[index]));
        s_constantsDirty = true;
    });
}

void nvCombinerParameterfv(GLenum pname, const GLfloat *params)
{
    if (pname == GL_CONSTANT_COLOR0_NV || pname == GL_CONSTANT_COLOR1_NV)
        changeConstant((int)(pname - GL_CONSTANT_COLOR0_NV), params);
    else
        nvCombinerParameteri(pname, (GLint)params[0]);
}

void nvCombinerParameteri(GLenum pname, GLint param)
{
    run([=] {
        if (pname == GL_NUM_GENERAL_COMBINERS_NV)
            change(s_combiner.stages, param < 1 ? 1 : param > MAX_STAGES ? MAX_STAGES : param, s_combinerDirty);
        else if (pname == GL_COLOR_SUM_CLAMP_NV)
            change(s_combiner.sumClamp, (GLint)(param != 0), s_combinerDirty);
    });
}

void nvCombinerStageParameterfv(GLenum stage, GLenum pname, const GLfloat *params)
{
    GLuint s = stage - GL_COMBINER0_NV, c = pname - GL_CONSTANT_COLOR0_NV;
    if (s < MAX_STAGES && c < 2)
        changeConstant((int)(FP_STAGE_CONSTANTS + 2 * s + c), params);
}

void nvFinalCombinerInput(GLenum variable, GLenum input, GLenum mapping, GLenum usage)
{
    GLuint v = variable - GL_VARIABLE_A_NV;
    if (v < 7)
        run([=] { changeInput(s_combiner.final[v], input, mapping, usage); });
}

static void changeTexture(size_t target, bool on)
{
    if (s_unit < 0 || s_unit >= MAX_UNITS)
        return;
    unsigned &bits = s_textures[s_unit];
    bits = on ? bits | (1u << target) : bits & ~(1u << target);
    GLenum enabled = 0;
    for (size_t i = 0; i < TARGETS; i++)
        if (bits & (1u << i))
            enabled = s_targets[i];
    change(s_combiner.texture[s_unit], enabled, s_combinerDirty);
}

bool nvEnable(GLenum cap, bool on)
{
    switch (cap)
    {
        case GL_REGISTER_COMBINERS_NV:
            run([=] { s_combinersOn = on; });
            return true;
        case GL_PER_STAGE_CONSTANTS_NV:
            run([=] { change(s_combiner.stageConstants, (GLint)on, s_combinerDirty); });
            return true;
        case GL_VERTEX_PROGRAM_NV: // GL_VERTEX_PROGRAM_ARB's number too
            run([=] { s_vertexOn = on; });
            return true;
        case GL_FOG:
            run([=] { change(s_combiner.fog, (GLint)on, s_combinerDirty); });
            return false;
        case GL_TEXTURE_GEN_S:
        case GL_TEXTURE_GEN_T:
        case GL_TEXTURE_GEN_R:
        case GL_TEXTURE_GEN_Q:
            run([=] {
                if (s_unit >= 0 && s_unit < MAX_UNITS)
                    s_generate[s_unit][cap - GL_TEXTURE_GEN_S] = on;
            });
            return false;
        default:
            for (size_t t = 0; t < TARGETS; t++)
                if (cap == s_targets[t])
                    run([=] { changeTexture(t, on); });
            return false;
    }
}

void nvActiveTexture(GLenum texture)
{
    run([=] { s_unit = (int)(texture - GL_TEXTURE0); });
}

void nvFog(GLenum pname, GLint param)
{
    if (pname == GL_FOG_MODE)
        run([=] { change(s_combiner.fogMode, param, s_combinerDirty); });
}

void nvGenPrograms(GLsizei n, GLuint *programs)
{
    for (GLsizei i = 0; i < n; i++)
    {
        programs[i] = s_nextProgram++;
        s_vertexPrograms[programs[i]];
    }
}

static void deleteVariants(VertexProgram &program)
{
    for (const VertexVariant &variant : program.variants)
        if (variant.id)
            glad_glDeleteProgramsARB(1, &variant.id);
    program.variants.clear();
    s_vertexDirty = true;
    s_vertexBound = 0;
}

void nvDeletePrograms(GLsizei n, const GLuint *programs)
{
    for (GLsizei i = 0; i < n; i++)
    {
        auto found = s_vertexPrograms.find(programs[i]);
        if (found == s_vertexPrograms.end())
            continue;
        deleteVariants(found->second);
        s_vertexPrograms.erase(found);
    }
}

bool nvIsProgram(GLuint program)
{
    return s_vertexPrograms.count(program) != 0;
}

void nvBindProgram(GLenum target, GLuint program)
{
    if (target == GL_VERTEX_PROGRAM_NV)
        run([=] { change(s_vertexProgram, program, s_vertexDirty); });
}

void nvLoadProgram(GLenum target, GLuint program, GLsizei len, const GLubyte *text)
{
    if (target != GL_VERTEX_PROGRAM_NV)
    {
        log_warn("NVIDIA's program %u, target 0x%04X: not translated", program, target);
        return;
    }
    VertexProgram &loaded = s_vertexPrograms[program];
    deleteVariants(loaded);
    loaded.text.assign((const char *)text, (size_t)len);
    if (program >= s_nextProgram)
        s_nextProgram = program + 1;
}

void nvTrackMatrix(GLenum target, GLuint address, GLenum matrix, GLenum transform)
{
    if (target != GL_VERTEX_PROGRAM_NV || address % 4 || address >= VP_PARAMETERS)
        return;
    run([=] {
        Track &track = s_tracks[address / 4];
        change(track.matrix, matrix, s_vertexDirty);
        change(track.transform, matrix ? transform : (GLenum)0, s_vertexDirty);
    });
}

void nvProgramParameter4f(GLenum target, GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w)
{
    if (target == GL_VERTEX_PROGRAM_NV && index < VP_PARAMETERS)
        run([=] { glad_glProgramEnvParameter4fARB(GL_VERTEX_PROGRAM_ARB, index, x, y, z, w); });
}

// --- The ARB programs

static GLuint compile(GLenum target, const std::string &text)
{
    GLuint id = 0;
    glad_glGenProgramsARB(1, &id);
    glad_glBindProgramARB(target, id);
    if (target == GL_VERTEX_PROGRAM_ARB)
        s_vertexBound = 0;
    while (glad_glGetError() != GL_NO_ERROR)
        ;
    glad_glProgramStringARB(target, GL_PROGRAM_FORMAT_ASCII_ARB, (GLsizei)text.size(), text.c_str());
    GLint position = -1;
    glad_glGetIntegerv(GL_PROGRAM_ERROR_POSITION_ARB, &position);
    if (glad_glGetError() != GL_NO_ERROR || position != -1)
    {
        log_error("NVIDIA's %s: translation refused at %d, %s\n%s",
                  target == GL_VERTEX_PROGRAM_ARB ? "vertex program" : "register combiners", position,
                  (const char *)glad_glGetString(GL_PROGRAM_ERROR_STRING_ARB), text.c_str());
        glad_glDeleteProgramsARB(1, &id);
        return 0;
    }
    log_debug("NVIDIA's %s, translated in %u:\n%s", target == GL_VERTEX_PROGRAM_ARB ? "vertex program" : "register combiners", id,
              text.c_str());
    return id;
}

// --- The vertex programs: ARB_vertex_program's grammar, but for the names of the attributes, results and parameters

static std::string vertexAttribute(const std::string &name)
{
    static const char *const names[][3] = {{"OPOS", "0", "vertex.position"}, {"WGHT", "1", "vertex.weight"},
                                           {"NRML", "2", "vertex.normal"},   {"COL0", "3", "vertex.color"},
                                           {"COL1", "4", "vertex.color.secondary"}, {"FOGC", "5", "vertex.fogcoord"}};
    for (const auto &entry : names)
        if (name == entry[0] || name == entry[1])
            return entry[2];
    int unit = name.compare(0, 3, "TEX") == 0 ? atoi(name.c_str() + 3) : atoi(name.c_str()) - 8;
    return "vertex.texcoord[" + std::to_string(unit) + "]";
}

static std::string vertexResult(const std::string &name)
{
    static const char *const names[][2] = {{"HPOS", "result.position"},        {"COL0", "result.color"},
                                           {"COL1", "result.color.secondary"}, {"BFC0", "result.color.back"},
                                           {"BFC1", "result.color.back.secondary"}, {"FOGC", "result.fogcoord"},
                                           {"PSIZ", "result.pointsize"}};
    for (const auto &entry : names)
        if (name == entry[0])
            return entry[1];
    return "result.texcoord[" + name.substr(3) + "]";
}

static std::string vertexParameter(int index)
{
    const Track &track = s_tracks[index / 4];
    std::string matrix;
    if (track.matrix == GL_MODELVIEW)
        matrix = "state.matrix.modelview";
    else if (track.matrix == GL_PROJECTION)
        matrix = "state.matrix.projection";
    else if (track.matrix == GL_TEXTURE)
        matrix = "state.matrix.texture";
    else if (track.matrix == GL_MODELVIEW_PROJECTION_NV)
        matrix = "state.matrix.mvp";
    else
        return "program.env[" + std::to_string(index) + "]";
    if (track.transform == GL_INVERSE_NV)
        matrix += ".inverse";
    else if (track.transform == GL_TRANSPOSE_NV)
        matrix += ".transpose";
    else if (track.transform == GL_INVERSE_TRANSPOSE_NV)
        matrix += ".invtrans";
    return matrix + ".row[" + std::to_string(index % 4) + "]";
}

static GLuint vertexTranslate(const std::string &source)
{
    size_t at = source.find("!!VP");
    if (at == std::string::npos)
        return 0;
    at += 7; // "!!VP1.0"
    std::string body;
    std::vector<std::string> results;
    bool registers[VP_REGISTERS] = {};
    while (at < source.size() && source[at])
    {
        char c = source[at], next = at + 1 < source.size() ? source[at + 1] : 0;
        bool start = !(isalnum((unsigned char)source[at - 1]) || source[at - 1] == '_');
        if (start && (c == 'v' || c == 'o' || c == 'c') && next == '[')
        {
            size_t end = source.find(']', at);
            if (end == std::string::npos)
                return 0;
            std::string name = source.substr(at + 2, end - at - 2);
            if (c == 'v')
                body += vertexAttribute(name);
            else if (c == 'o')
            {
                std::string result = vertexResult(name);
                body += result;
                bool known = false;
                for (const std::string &other : results)
                    known = known || other == result;
                if (!known)
                    results.push_back(result);
            }
            else if (isdigit((unsigned char)name[0]))
                body += vertexParameter(atoi(name.c_str()) % VP_PARAMETERS);
            else // relative to A0: in none of the games
            {
                log_error("NVIDIA's vertex program: c[%s] not translated", name.c_str());
                return 0;
            }
            at = end + 1;
            continue;
        }
        if (start && c == 'R' && isdigit((unsigned char)next))
        {
            int index = atoi(source.c_str() + at + 1);
            if (index < VP_REGISTERS)
                registers[index] = true;
        }
        body += c;
        at++;
    }
    // NVIDIA's registers start at 0, 0, 0, 0 and its results at 0, 0, 0, 1
    std::string text = "!!ARBvp1.0\n";
    for (int i = 0; i < VP_REGISTERS; i++)
        if (registers[i])
            text += "TEMP R" + std::to_string(i) + ";\nMOV R" + std::to_string(i) + ", {0.0, 0.0, 0.0, 0.0};\n";
    for (const std::string &result : results)
        if (result != "result.position" && result != "result.fogcoord" && result != "result.pointsize")
            text += "MOV " + result + ", {0.0, 0.0, 0.0, 1.0};\n";
    return compile(GL_VERTEX_PROGRAM_ARB, text + body);
}

// --- The combiners

static const char *registerName(GLenum input)
{
    switch (input)
    {
        case GL_PRIMARY_COLOR_NV:
            return "PRI";
        case GL_SECONDARY_COLOR_NV:
            return "SEC";
        case GL_SPARE0_NV:
            return "SP0";
        case GL_SPARE1_NV:
            return "SP1";
        case GL_TEXTURE0:
            return "TX0";
        case GL_TEXTURE1:
            return "TX1";
        case GL_TEXTURE2:
            return "TX2";
        case GL_TEXTURE3:
            return "TX3";
        case GL_FOG:
            return "FOG";
        case GL_SPARE0_PLUS_SECONDARY_COLOR_NV:
            return "SPS";
        case GL_E_TIMES_F_NV:
            return "EXF";
        default:
            return NULL;
    }
}

// An input of a combiner into the register `to`, under the mask .xyz (the RGB portion) or .w (alpha's)
static void addInput(std::string &text, const std::string &to, const std::string &mask, const Input &in, int stage)
{
    const char *usage = in.usage == GL_ALPHA ? ".w" : in.usage == GL_BLUE ? ".z" : "";
    std::string from;
    if (in.input == GL_CONSTANT_COLOR0_NV || in.input == GL_CONSTANT_COLOR1_NV)
    {
        int index = (int)(in.input - GL_CONSTANT_COLOR0_NV);
        if (s_combiner.stageConstants && stage >= 0)
            index += FP_STAGE_CONSTANTS + 2 * stage;
        from = "program.env[" + std::to_string(index) + "]" + usage;
    }
    else if (const char *name = registerName(in.input))
        from = std::string(name) + usage;
    else // GL_ZERO
        from = "K.x";
    const std::string dest = to + mask;
    switch (in.mapping)
    {
        case GL_SIGNED_IDENTITY_NV:
            text += "MOV " + dest + ", " + from + ";\n";
            break;
        case GL_SIGNED_NEGATE_NV:
            text += "MOV " + dest + ", -" + from + ";\n";
            break;
        case GL_UNSIGNED_INVERT_NV:
            text += "MOV_SAT " + dest + ", " + from + ";\nSUB " + dest + ", K.y, " + to + ";\n";
            break;
        case GL_EXPAND_NORMAL_NV:
            text += "MAX " + dest + ", " + from + ", K.x;\nMAD " + dest + ", " + to + ", K.z, -K.y;\n";
            break;
        case GL_EXPAND_NEGATE_NV:
            text += "MAX " + dest + ", " + from + ", K.x;\nMAD " + dest + ", " + to + ", -K.z, K.y;\n";
            break;
        case GL_HALF_BIAS_NORMAL_NV:
            text += "MAX " + dest + ", " + from + ", K.x;\nSUB " + dest + ", " + to + ", K.w;\n";
            break;
        case GL_HALF_BIAS_NEGATE_NV:
            text += "MAX " + dest + ", " + from + ", K.x;\nSUB " + dest + ", K.w, " + to + ";\n";
            break;
        default: // GL_UNSIGNED_IDENTITY_NV
            text += "MAX " + dest + ", " + from + ", K.x;\n";
            break;
    }
}

// An output's bias and scale, then its limits, -1 to 1
static void addScale(std::string &text, const std::string &reg, const std::string &mask, const Portion &portion)
{
    const std::string dest = reg + mask;
    if (portion.bias == GL_BIAS_BY_NEGATIVE_ONE_HALF_NV)
        text += "SUB " + dest + ", " + reg + ", K.w;\n";
    if (portion.scale == GL_SCALE_BY_TWO_NV)
        text += "MUL " + dest + ", " + reg + ", K.z;\n";
    else if (portion.scale == GL_SCALE_BY_FOUR_NV)
        text += "MUL " + dest + ", " + reg + ", 4.0;\n";
    else if (portion.scale == GL_SCALE_BY_ONE_HALF_NV)
        text += "MUL " + dest + ", " + reg + ", K.w;\n";
    text += "MAX " + dest + ", " + reg + ", -K.y;\nMIN " + dest + ", " + reg + ", K.y;\n";
}

static const char *targetName(GLenum target)
{
    switch (target)
    {
        case GL_TEXTURE_1D:
            return "1D";
        case GL_TEXTURE_2D:
            return "2D";
        case GL_TEXTURE_RECTANGLE:
            return "RECT";
        case GL_TEXTURE_3D:
            return "3D";
        default:
            return "CUBE";
    }
}

static GLuint combinerTranslate()
{
    static const char *const variables[] = {"VA", "VB", "VC", "VD"};
    static const char *const masks[] = {".xyz", ".w"};
    const CombinerState &state = s_combiner;
    std::string text = "!!ARBfp1.0\n"
                       "PARAM K = {0.0, 1.0, 2.0, 0.5};\n"
                       "TEMP PRI, SEC, SP0, SP1, TX0, TX1, TX2, TX3, FOG, SPS, EXF;\n"
                       "TEMP VA, VB, VC, VD, AB, CD, SUM;\n"
                       "MOV_SAT PRI, fragment.color.primary;\n"
                       "MOV_SAT SEC, fragment.color.secondary;\n"
                       "MOV SP0, K.x;\nMOV SP1, K.x;\n";
    for (int i = 0; i < MAX_UNITS; i++)
    {
        const std::string unit = std::to_string(i);
        if (!state.texture[i])
            text += "MOV TX" + unit + ", K.x;\n";
        else
            text += (state.texture[i] == GL_TEXTURE_CUBE_MAP ? "TEX TX" : "TXP TX") + unit + ", fragment.texcoord[" + unit +
                    "], texture[" + unit + "], " + targetName(state.texture[i]) + ";\n";
    }
    text += "MOV SP0.w, TX0.w;\n";

    // The fog register: the fog's colour, and its factor in alpha
    text += "MOV FOG, state.fog.color;\n";
    if (!state.fog)
        text += "MOV FOG.w, K.y;\n";
    else if (state.fogMode == GL_LINEAR)
        text += "SUB FOG.w, state.fog.params.z, fragment.fogcoord.x;\nMUL_SAT FOG.w, FOG.w, state.fog.params.w;\n";
    else
    {
        text += "MUL FOG.w, state.fog.params.x, fragment.fogcoord.x;\n";
        if (state.fogMode == GL_EXP2)
            text += "MUL FOG.w, FOG.w, FOG.w;\n";
        text += "MUL FOG.w, FOG.w, -1.442695;\nEX2_SAT FOG.w, FOG.w;\n"; // e^-x
    }

    for (int s = 0; s < state.stages; s++)
    {
        for (int p = 0; p < 2; p++)
        {
            const Portion &portion = state.stage[s][p];
            const std::string mask = masks[p];
            for (int i = 0; i < 4; i++)
                addInput(text, variables[i], mask, portion.in[i], s);
            text += (portion.abDot && !p ? "DP3 AB" : "MUL AB") + mask + ", VA, VB;\n";
            text += (portion.cdDot && !p ? "DP3 CD" : "MUL CD") + mask + ", VC, VD;\n";
            if (portion.mux) // spare0's alpha as it came into the stage: A * B below a half, C * D above
                text += "SUB SUM" + mask + ", SP0.w, K.w;\nCMP SUM" + mask + ", SUM, AB, CD;\n";
            else
                text += "ADD SUM" + mask + ", AB, CD;\n";
            addScale(text, "AB", mask, portion);
            addScale(text, "CD", mask, portion);
            addScale(text, "SUM", mask, portion);
        }
        for (int p = 0; p < 2; p++) // both portions read the registers as they came into the stage
        {
            const Portion &portion = state.stage[s][p];
            const GLenum outputs[] = {portion.ab, portion.cd, portion.sum};
            static const char *const from[] = {"AB", "CD", "SUM"};
            for (int i = 0; i < 3; i++)
                if (const char *name = registerName(outputs[i]))
                    text += std::string("MOV ") + name + masks[p] + ", " + from[i] + ";\n";
        }
    }

    // The final combiner: A * B + (1 - A) * C + D, and G in alpha
    text += "MAX SPS, SP0, K.x;\nADD SPS.xyz, SPS, SEC;\n";
    if (state.sumClamp)
        text += "MIN SPS.xyz, SPS, K.y;\n";
    addInput(text, "VA", ".xyz", state.final[4], -1);
    addInput(text, "VB", ".xyz", state.final[5], -1);
    text += "MUL EXF.xyz, VA, VB;\n";
    for (int i = 0; i < 4; i++)
        addInput(text, variables[i], ".xyz", state.final[i], -1);
    text += "LRP SUM.xyz, VA, VB, VC;\nADD SUM.xyz, SUM, VD;\n";
    addInput(text, "SUM", ".w", state.final[6], -1);
    text += "MOV_SAT result.color, SUM;\nEND\n";
    return compile(GL_FRAGMENT_PROGRAM_ARB, text);
}

// --- The fixed function's vertices, with its texture coordinates generated (reflections): Intel's driver leaves them at 0
// under a fragment program. The same computations as a vertex program, for these draws only.

struct FixedState
{
    GLint lighting, normalize, localViewer, separateSpecular;
    GLint colorMaterial; // the parameter that follows the vertices' colours, 0 for none
    GLint light[8];      // 0 off, 1 directional, 2 positional, 3 positional with a cone
    GLint units[MAX_UNITS];
    GLint gen[MAX_UNITS][4]; // S, T, R, Q: the mode, 0 for none
};

static std::vector<std::pair<FixedState, GLuint>> s_fixedPrograms;

static bool generatesCoordinates()
{
    for (int i = 0; i < MAX_UNITS; i++)
        for (int c = 0; s_combiner.texture[i] && c < 4; c++)
            if (s_generate[i][c])
                return true;
    return false;
}

static FixedState fixedState()
{
    FixedState state;
    memset(&state, 0, sizeof(state));
    state.lighting = glad_glIsEnabled(GL_LIGHTING);
    state.normalize = glad_glIsEnabled(GL_NORMALIZE) || glad_glIsEnabled(GL_RESCALE_NORMAL);
    if (state.lighting)
    {
        GLint control = 0;
        glad_glGetIntegerv(GL_LIGHT_MODEL_LOCAL_VIEWER, &state.localViewer);
        glad_glGetIntegerv(GL_LIGHT_MODEL_COLOR_CONTROL, &control);
        state.separateSpecular = control == GL_SEPARATE_SPECULAR_COLOR;
        if (glad_glIsEnabled(GL_COLOR_MATERIAL))
            glad_glGetIntegerv(GL_COLOR_MATERIAL_PARAMETER, &state.colorMaterial);
        for (int i = 0; i < 8; i++)
            if (glad_glIsEnabled(GL_LIGHT0 + i))
            {
                GLfloat position[4], cutoff;
                glad_glGetLightfv(GL_LIGHT0 + i, GL_POSITION, position);
                glad_glGetLightfv(GL_LIGHT0 + i, GL_SPOT_CUTOFF, &cutoff);
                state.light[i] = position[3] == 0.0f ? 1 : cutoff == 180.0f ? 2 : 3;
            }
    }
    for (int i = 0; i < MAX_UNITS; i++)
    {
        state.units[i] = s_combiner.texture[i] != 0;
        if (!state.units[i])
            continue;
        glad_glActiveTexture(GL_TEXTURE0 + i);
        for (int c = 0; c < 4; c++)
            if (s_generate[i][c])
                glad_glGetTexGeniv(GL_S + c, GL_TEXTURE_GEN_MODE, &state.gen[i][c]);
    }
    glad_glActiveTexture(GL_TEXTURE0 + s_unit);
    return state;
}

static void addLight(std::string &text, const FixedState &state, int index, const char *ambient, const char *diffuse, const char *specular)
{
    const std::string light = "state.light[" + std::to_string(index) + "]";
    text += "MOV ATT, K.y;\n";
    if (state.light[index] == 1)
        text += "DP3 DIR.w, " + light + ".position, " + light + ".position;\nRSQ DIR.w, DIR.w;\nMUL DIR.xyz, DIR.w, " + light + ".position;\n";
    else // the direction to it, and its attenuation: 1 / (k0 + k1 d + k2 d^2)
    {
        text += "ADD DIR.xyz, " + light + ".position, -EYE;\nDP3 TMP.w, DIR, DIR;\nRSQ DIR.w, TMP.w;\nMUL DIR.xyz, DIR.w, DIR;\n"
                "DST TMP, TMP.wwww, DIR.wwww;\nDP3 TMP.x, TMP, " + light + ".attenuation;\nRCP ATT.x, TMP.x;\n";
        if (state.light[index] == 3) // its cone
            text += "DP3 TMP.x, -DIR, " + light + ".spot.direction;\nSGE TMP.y, TMP.x, " + light + ".spot.direction.w;\nMAX TMP.x, TMP.x, K.x;\n"
                    "POW TMP.x, TMP.x, " + light + ".attenuation.w;\nMUL TMP.x, TMP.x, TMP.y;\nMUL ATT.x, ATT.x, TMP.x;\n";
    }
    // The half vector, towards the eye: at infinity along z, or where it is
    if (state.localViewer)
        text += "ADD TMP.xyz, DIR, -TOE;\n";
    else
        text += "ADD TMP.xyz, DIR, K.xxyx;\n";
    text += "DP3 TMP.w, TMP, TMP;\nRSQ TMP.w, TMP.w;\nMUL TMP.xyz, TMP.w, TMP;\n"
            "DP3 COE.x, NRM, DIR;\nDP3 COE.y, NRM, TMP;\nMOV COE.w, state.material.shininess.x;\nLIT COE, COE;\n";
    text += "MUL TMP.xyz, " + light + ".ambient, " + ambient + ";\nMAD PRI.xyz, TMP, ATT.x, PRI;\n";
    text += "MUL TMP.xyz, " + light + ".diffuse, " + diffuse + ";\nMUL TMP.xyz, TMP, COE.y;\nMAD PRI.xyz, TMP, ATT.x, PRI;\n";
    text += "MUL TMP.xyz, " + light + ".specular, " + specular + ";\nMUL TMP.xyz, TMP, COE.z;\nMAD SPE.xyz, TMP, ATT.x, SPE;\n";
}

static GLuint fixedTranslate(const FixedState &state)
{
    std::string text = "!!ARBvp1.0\nOPTION ARB_position_invariant;\n"
                       "PARAM K = {0.0, 1.0, 2.0, 0.5};\n"
                       "TEMP EYE, TOE, NRM, REF, SPH, PRI, SPE, DIR, ATT, TMP, COE, CRD;\n";
    for (int i = 0; i < 4; i++)
        text += "DP4 EYE." + std::string(1, "xyzw"[i]) + ", state.matrix.modelview.row[" + std::to_string(i) + "], vertex.position;\n";
    for (int i = 0; i < 3; i++)
        text += "DP3 NRM." + std::string(1, "xyz"[i]) + ", state.matrix.modelview.invtrans.row[" + std::to_string(i) + "], vertex.normal;\n";
    if (state.normalize)
        text += "DP3 NRM.w, NRM, NRM;\nRSQ NRM.w, NRM.w;\nMUL NRM.xyz, NRM.w, NRM;\n";
    // TOE: from the eye to the vertex; REF: reflected on it; SPH: the sphere map's coordinates
    text += "DP3 TOE.w, EYE, EYE;\nRSQ TOE.w, TOE.w;\nMUL TOE.xyz, TOE.w, EYE;\n"
            "DP3 REF.w, NRM, TOE;\nMUL REF.w, REF.w, K.z;\nMAD REF.xyz, -REF.w, NRM, TOE;\n"
            "ADD SPH.xyz, REF, K.xxyx;\nDP3 SPH.w, SPH, SPH;\nRSQ SPH.w, SPH.w;\nMUL SPH.w, SPH.w, K.w;\nMAD SPH.xy, REF, SPH.w, K.w;\n"
            "ABS result.fogcoord.x, EYE.z;\n";

    if (!state.lighting)
        text += "MOV result.color, vertex.color;\nMOV result.color.secondary, vertex.color.secondary;\n";
    else
    {
        const GLint follows = state.colorMaterial;
        const char *emission = follows == GL_EMISSION ? "vertex.color" : "state.material.emission";
        const char *specular = follows == GL_SPECULAR ? "vertex.color" : "state.material.specular";
        const char *ambient = follows == GL_AMBIENT || follows == GL_AMBIENT_AND_DIFFUSE ? "vertex.color" : "state.material.ambient";
        const char *diffuse = follows == GL_DIFFUSE || follows == GL_AMBIENT_AND_DIFFUSE ? "vertex.color" : "state.material.diffuse";
        text += std::string("MOV PRI, ") + ambient + ";\nMUL PRI, PRI, state.lightmodel.ambient;\nADD PRI, PRI, " + emission +
                ";\nMOV SPE, K.x;\n";
        for (int i = 0; i < 8; i++)
            if (state.light[i])
                addLight(text, state, i, ambient, diffuse, specular);
        if (!state.separateSpecular)
            text += "ADD PRI.xyz, PRI, SPE;\nMOV SPE, K.x;\n";
        text += std::string("MOV result.color.xyz, PRI;\nMOV result.color.w, ") + diffuse + ".w;\nMOV result.color.secondary, SPE;\n";
    }

    for (int u = 0; u < MAX_UNITS; u++)
    {
        if (!state.units[u])
            continue;
        const std::string unit = std::to_string(u);
        text += "MOV CRD, vertex.texcoord[" + unit + "];\n";
        for (int c = 0; c < 4; c++)
        {
            const std::string dest = "CRD." + std::string(1, "xyzw"[c]), coordinate(1, "strq"[c]), from(1, "xyzw"[c]);
            switch (state.gen[u][c])
            {
                case 0:
                    break;
                case GL_OBJECT_LINEAR:
                    text += "DP4 " + dest + ", vertex.position, state.texgen[" + unit + "].object." + coordinate + ";\n";
                    break;
                case GL_EYE_LINEAR:
                    text += "DP4 " + dest + ", EYE, state.texgen[" + unit + "].eye." + coordinate + ";\n";
                    break;
                default:
                    text += "MOV " + dest + ", " + (state.gen[u][c] == GL_SPHERE_MAP ? "SPH." : state.gen[u][c] == GL_NORMAL_MAP ? "NRM." : "REF.") +
                            from + ";\n";
                    break;
            }
        }
        for (int i = 0; i < 4; i++)
            text += "DP4 result.texcoord[" + unit + "]." + std::string(1, "xyzw"[i]) + ", state.matrix.texture[" + unit + "].row[" +
                    std::to_string(i) + "], CRD;\n";
    }
    return compile(GL_VERTEX_PROGRAM_ARB, text + "END\n");
}

static GLuint fixedProgram()
{
    const FixedState state = fixedState();
    for (const auto &program : s_fixedPrograms)
        if (memcmp(&program.first, &state, sizeof(state)) == 0)
            return program.second;
    GLuint id = fixedTranslate(state);
    s_fixedPrograms.push_back({state, id});
    return id;
}

// --- Before each draw

static void bindFragment()
{
    static GLuint current = 0;
    if (s_combinersOn && s_combinerDirty)
    {
        s_combinerDirty = false;
        bool found = false;
        for (const auto &program : s_fragmentPrograms)
            if (memcmp(&program.first, &s_combiner, sizeof(s_combiner)) == 0)
            {
                current = program.second;
                found = true;
                break;
            }
        if (!found)
        {
            current = combinerTranslate();
            s_fragmentPrograms.push_back({s_combiner, current});
        }
        glad_glBindProgramARB(GL_FRAGMENT_PROGRAM_ARB, current);
    }
    if (!s_combinersOn || !current)
    {
        glad_glDisable(GL_FRAGMENT_PROGRAM_ARB);
        return;
    }
    if (s_constantsDirty)
    {
        s_constantsDirty = false;
        for (int i = 0; i < FP_PARAMETERS; i++)
            glad_glProgramEnvParameter4fvARB(GL_FRAGMENT_PROGRAM_ARB, i, s_constants[i]);
    }
    glad_glEnable(GL_FRAGMENT_PROGRAM_ARB);
}

static GLuint vertexVariant()
{
    auto found = s_vertexPrograms.find(s_vertexProgram);
    if (found == s_vertexPrograms.end())
        return 0;
    VertexProgram &program = found->second;
    for (const VertexVariant &variant : program.variants)
        if (memcmp(variant.tracks, s_tracks, sizeof(s_tracks)) == 0)
            return variant.id;
    VertexVariant variant;
    memcpy(variant.tracks, s_tracks, sizeof(s_tracks));
    variant.id = vertexTranslate(program.text);
    program.variants.push_back(variant);
    return variant.id;
}

static void bindVertex()
{
    static GLuint current = 0;
    if (s_vertexOn && s_vertexDirty)
    {
        s_vertexDirty = false;
        current = vertexVariant();
    }
    GLuint wanted = s_vertexOn ? current : s_combinersOn && generatesCoordinates() ? fixedProgram() : 0;
    if (wanted && wanted != s_vertexBound)
    {
        glad_glBindProgramARB(GL_VERTEX_PROGRAM_ARB, wanted);
        s_vertexBound = wanted;
    }
    if (wanted)
        glad_glEnable(GL_VERTEX_PROGRAM_ARB);
    else
        glad_glDisable(GL_VERTEX_PROGRAM_ARB);
}

void nvBeforeDraw()
{
    if (!nvEmulated())
        return;
    initState();
    bindFragment();
    bindVertex();
}
