#pragma once
#include <glad/gl.h>

// NVIDIA's register combiners (NV_register_combiners, NV_register_combiners2) and vertex programs (NV_vertex_program
// 1.0 / 1.1) for the drivers that have neither, Intel's and AMD's: translated into ARB_fragment_program and
// ARB_vertex_program. Gaelco's three games draw with them. The calls below are the game's, from glHooks.cpp.

bool nvEmulated(); // the game's calls are for here, not for the driver

void nvCombinerInput(GLenum stage, GLenum portion, GLenum variable, GLenum input, GLenum mapping, GLenum usage);
void nvCombinerOutput(GLenum stage, GLenum portion, GLenum ab, GLenum cd, GLenum sum, GLenum scale, GLenum bias, bool abDot, bool cdDot,
                      bool muxSum);
void nvCombinerParameterfv(GLenum pname, const GLfloat *params);
void nvCombinerParameteri(GLenum pname, GLint param);
void nvCombinerStageParameterfv(GLenum stage, GLenum pname, const GLfloat *params);
void nvFinalCombinerInput(GLenum variable, GLenum input, GLenum mapping, GLenum usage);

void nvGenPrograms(GLsizei n, GLuint *programs);
void nvDeletePrograms(GLsizei n, const GLuint *programs);
void nvBindProgram(GLenum target, GLuint program);
void nvLoadProgram(GLenum target, GLuint program, GLsizei len, const GLubyte *text);
bool nvIsProgram(GLuint program);
void nvTrackMatrix(GLenum target, GLuint address, GLenum matrix, GLenum transform);
void nvProgramParameter4f(GLenum target, GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w);

// glEnable / glDisable: true when the capability is NVIDIA's, kept from the driver
bool nvEnable(GLenum cap, bool on);
void nvActiveTexture(GLenum texture);
void nvFog(GLenum pname, GLint param);

// The display lists: the calls above made while one is compiled are made again when it is called
void nvNewList(GLuint list, GLenum mode);
void nvEndList();
void nvCallList(GLuint list);
void nvDeleteLists(GLuint list, GLsizei range);

void nvBeforeDraw(); // binds the programs of the state above
