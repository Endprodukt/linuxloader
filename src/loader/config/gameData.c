#include "gameData.h"
#include "config.h"

static const GameData gameData[] = {
    {AFTER_BURNER_CLIMAX_SBLR, "After Burner Climax", "abc", "DVP-0009", "SBLR", "2006", "640x480", WORKING, SEGA_TYPE_1, FLYING, 640, 480, GROUP_ABC, 0, 0, 0, 0, 0, 0, YELLOW},
    {AFTER_BURNER_CLIMAX_SBLR_REVA, "After Burner Climax Rev A", "abc-rev-a", "DVP-0009A", "SBLR", "2006", "640x480", WORKING, SEGA_TYPE_1, FLYING, 640, 480, GROUP_ABC, 0, 0, 0, 0, 0, 0, YELLOW},
    {AFTER_BURNER_CLIMAX_SBLR_REVB, "After Burner Climax Rev B", "abc-rev-b", "DVP-0009B", "SBLR", "2006", "640x480", WORKING, SEGA_TYPE_1, FLYING, 640, 480, GROUP_ABC, 0, 0, 0, 0, 0, 0, YELLOW},
    {AFTER_BURNER_CLIMAX_SDX_SBMN, "After Burner Climax SDX", "abc-sdx", "DVP-0018", "SBMN", "2006 ?", "640x480", WORKING, SEGA_TYPE_1, FLYING, 640, 480, GROUP_ABC, 0, 0, 0, 0, 0, 0, YELLOW},
    {AFTER_BURNER_CLIMAX_SDX_SBMN_REVA, "After Burner Climax SDX Rev A", "abc-sdx-rev-a", "DVP-0018A", "SBMN", "2006 ?", "640x480", WORKING, SEGA_TYPE_1, FLYING, 640, 480, GROUP_ABC, 0, 0, 0, 0, 0, 0, YELLOW},
    {AFTER_BURNER_CLIMAX_SE_SBLR, "After Burner Climax SE", "abc-se", "DVP-0031", "SBLR", "2006 ?", "", WORKING, SEGA_TYPE_1, FLYING, 640, 480, GROUP_ABC, 0, 0, 0, 0, 0, 0, YELLOW},
    {AFTER_BURNER_CLIMAX_SE_SBLR_REVA, "After Burner Climax SE Rev A", "abc-se-rev-a", "DVP-0031A", "SBLR", "2006 ?", "", WORKING, SEGA_TYPE_1, FLYING, 640, 480, GROUP_ABC, 0, 0, 0, 0, 0, 0, YELLOW},
    {GHOST_SQUAD_EVOLUTION_SBNJ, "Ghost Squad Evolution", "gsevo", "DVP-0029A", "SBNJ", "2007", "640x480", WORKING, SEGA_TYPE_1, SHOOTING, 640, 480, -1, 0, 0, 0, 0, 0, 0, RED},
    {HARLEY_DAVIDSON_SBRG, "Harley-Davidson: King of the Road", "harley", "DVP-5007", "SBRG", "2009", "1360x768", WORKING, SEGA_TYPE_3, DRIVING, 1360, 768, -1, 0, 0, 0, 0, 0, 0, RED},
    {HUMMER_SBQN, "Hummer SDLX", "hummer-sdlx", "DVP-0057", "SBQN", "2008", "", WORKING, SEGA_TYPE_3, DRIVING, 1280, 768, GROUP_HUMMER, 0, 1, 0, 0, 0, 0, YELLOW},
    {HUMMER_SBQN_REVB, "Hummer", "hummer", "DVP-0057B", "SBQN", "2008", "1280x768", WORKING, SEGA_TYPE_3, DRIVING, 1280, 768, GROUP_HUMMER, 0, 1, 0, 0, 0, 0, YELLOW},
    {HUMMER_EXTREME_SBST, "Hummer Extreme", "hummer-ext", "DVP-0079", "SBST", "2009", "", WORKING, SEGA_TYPE_3, DRIVING, 1280, 768, GROUP_HUMMER, 0, 1, 0, 0, 0, 0, YELLOW},
    {HUMMER_EXTREME_MDX_SBTL, "Hummer Extreme MDX", "hummer-ext-mdx", "DVP-0083", "SBTL", "2009", "1280x768", WORKING, SEGA_TYPE_3, DRIVING, 1280, 768, GROUP_HUMMER, 0, 1, 0, 0, 0, 0, YELLOW},
    {INITIALD_4_EXP_SBNK_REVB, "Initial D Arcade Stage 4 Export Rev B", "id4-exp-rev-b", "DVP-0030B", "SBNK", "2007", "1360x768", WORKING, SEGA_TYPE_3, DRIVING, 1360, 768, GROUP_ID4_EXP, 0, 0, 0, 0, 1, 0, YELLOW},
    {INITIALD_4_EXP_SBNK_REVC, "Initial D Arcade Stage 4 Export Rev C", "id4-exp-rev-c", "DVP-0030C", "SBNK", "2007", "1360x768", WORKING, SEGA_TYPE_3, DRIVING, 1360, 768, GROUP_ID4_EXP, 0, 0, 0, 0, 1, 0, YELLOW},
    {INITIALD_4_EXP_SBNK_REVD, "Initial D Arcade Stage 4 Export Rev D", "id4-exp-rev-d", "DVP-0030D", "SBNK", "2007", "1360x768", WORKING, SEGA_TYPE_3, DRIVING, 1360, 768, GROUP_ID4_EXP, 0, 0, 0, 0, 1, 0, YELLOW},
    {INITIALD_4_SBML_REVA, "Initial D Arcade Stage 4 Rev A", "id4-rev-a", "DVP-0019A", "SBML", "2007", "1360x768", WORKING, SEGA_TYPE_3, DRIVING, 1360, 768, GROUP_ID4_JAP, 0, 0, 0, 0, 1, 0, YELLOW},
    {INITIALD_4_SBML_REVB, "Initial D Arcade Stage 4 Rev B", "id4-rev-b", "DVP-0019B", "SBML", "2007", "1360x768", WORKING, SEGA_TYPE_3, DRIVING, 1360, 768, GROUP_ID4_JAP, 0, 0, 0, 0, 1, 0, YELLOW},
    {INITIALD_4_SBML_REVC, "Initial D Arcade Stage 4 Rev C", "id4-rev-c", "DVP-0019C", "SBML", "2007", "1360x768", WORKING, SEGA_TYPE_3, DRIVING, 1360, 768, GROUP_ID4_JAP, 0, 0, 0, 0, 1, 0, YELLOW},
    {INITIALD_4_SBML_REVD, "Initial D Arcade Stage 4 Rev D", "id4-rev-d", "DVP-0019D", "SBML", "2007", "1360x768", WORKING, SEGA_TYPE_3, DRIVING, 1360, 768, GROUP_ID4_JAP, 0, 0, 0, 0, 1, 0, YELLOW},
    {INITIALD_4_SBML_SERVERBOX, "Initial D Arcade Stage 4 Rev D Serverbox", "id4-rev-d-serverbox", "DVP-0019D", "SBML", "2007", "640x480", WORKING, SEGA_TYPE_3, DRIVING, 640, 480, GROUP_ID_SERVERBOX, 0, 0, 0, 0, 1, 0, YELLOW},
    {INITIALD_4_SBML_REVG, "Initial D Arcade Stage 4 Rev G", "id4-rev-g", "DVP-0019G", "SBML", "2007", "1360x768", WORKING, SEGA_TYPE_3, DRIVING, 1360, 768, GROUP_ID4_JAP, 0, 0, 0, 0, 1, 0, YELLOW},
    {INITIALD_4_SBML_REVZ, "Initial D Arcade Stage 4 Rev Z", "id4-rev-z", "DVP-0019Z", "SBML", "2009", "1360x768", WORKING, SEGA_TYPE_3, DRIVING, 1360, 768, GROUP_ID4_JAP, 0, 0, 0, 0, 1, 0, YELLOW},
    {INITIALD_5_EXP_SBRY, "Initial D5 EXP", "id5-exp", "DVP-0075", "SBRY", "2009", "1360x768", WORKING, SEGA_TYPE_3, DRIVING, 1360, 768, GROUP_ID5, 0, 0, 0, 0, 1, 0, YELLOW},
    {INITIALD_5_EXP20_SBTS, "Initial D5 EXP 2.0", "id5-exp-20", "DVP-0084", "SBTS", "2009", "1360x768", WORKING, SEGA_TYPE_3, DRIVING, 1360, 768, GROUP_ID5, 0, 0, 0, 0, 1, 0, YELLOW},
    {INITIALD_5_EXP20_SBTS_REVA, "Initial D5 5 EXP 2.0", "id5-exp-20a", "DVP-0084A", "SBTS", "2009", "1360x768", WORKING, SEGA_TYPE_3, DRIVING, 1360, 768, GROUP_ID5, 0, 0, 0, 0, 1, 0, YELLOW},
    {INITIALD_5_JAP_SBQZ_REVA, "Initial D Arcade Stage 5 Rev A", "id5-jap-rev-a", "DVP-0070A", "SBQZ", "2009", "1360x768", WORKING, SEGA_TYPE_3, DRIVING, 1360, 768, GROUP_ID5, 0, 0, 0, 0, 1, 0, YELLOW},
    {INITIALD_5_JAP_SBQZ_REVC, "Initial D Arcade Stage 5 Rev C", "id5-jap-rev-c", "DVP-0070C", "SBQZ", "2009", "1360x768", WORKING, SEGA_TYPE_3, DRIVING, 1360, 768, GROUP_ID5, 0, 0, 0, 0, 1, 0, YELLOW},
    {INITIALD_5_JAP_SBQZ_REVF, "Initial D Arcade Stage 5 Rev F", "id5-jap-rev-f", "DVP-0070F", "SBQZ", "2009", "1360x768", WORKING, SEGA_TYPE_3, DRIVING, 1360, 768, GROUP_ID5, 0, 0, 0, 0, 1, 0, YELLOW},
    {INITIALD_5_JAP_SBQZ_SERVERBOX, "Initial D Arcade Stage 5 ServerBox", "id5-jap-serverbox", "DVP-0070F", "SBQZ", "2009", "640x480", WORKING, SEGA_TYPE_3, DRIVING, 640, 480, GROUP_ID_SERVERBOX, 0, 0, 0, 0, 1, 0, YELLOW},
    {LETS_GO_JUNGLE_SBLU, "Let's Go Jungle! Lost on the Island of Spice!", "lgj", "DVP-0011", "SBLU", "2006", "1360x768", WORKING, SEGA_TYPE_3, SHOOTING, 1360, 768, GROUP_LGJ, 0, 0, 0, 0, 0, 0, YELLOW},
    {LETS_GO_JUNGLE_SBLU_REVA, "Let's Go Jungle! Lost on the Island of Spice! Rev A", "lgj-rev-a", "DVP-0011A", "SBLU", "2006", "1360x768", WORKING, SEGA_TYPE_3, SHOOTING, 1360, 768, GROUP_LGJ, 0, 0, 0, 0, 0, 0, YELLOW},
    {LETS_GO_JUNGLE_SBNR_SPECIAL, "Let's Go Jungle! Special!", "lgj-sp", "DVP-0036", "SBNR", "2007", "1024x768", WORKING, SEGA_TYPE_3, SHOOTING, 1024, 768, GROUP_LGJ, 1, 0, 0, 0, 0, 0, YELLOW},
    {MJ4_EVO_SBTA, "SEGA Network Taisen Mahjong MJ4 Evolution", "mj4-evo", "DVP-0081", "SBTA", "2008", "1024x768", WORKING, SEGA_TYPE_3, MAHJONG, 1024, 768, -1, 0, 0, 0, 0, 0, 1, YELLOW},
    {MJ4_SBPN_REVG, "SEGA Network Taisen Mahjong MJ4", "mj4-rev-g", "DVP-0049G", "SBPN", "2007", "1024x768", WORKING, SEGA_TYPE_3, MAHJONG, 1024, 768, -1, 0, 0, 0, 0, 0, 1, YELLOW},
    {OUTRUN_2_SP_SDX_SBMB, "Outrun 2 SP SDX", "outrun2", "DVP-0015", "SBMB", "2006", "800x480", WORKING, SEGA_TYPE_3, DRIVING, 800, 480, GROUP_OUTRUN, 0, 1, 1, 0, 0, 0, YELLOW},
    {OUTRUN_2_SP_SDX_SBMB_TEST, "Outrun 2 SP SDX", "outrun2", "DVP-0015", "SBMB", "2006", "800x480", WORKING, SEGA_TYPE_3, DRIVING, 800, 480, GROUP_OUTRUN_TEST, 0, 1, 1, 0, 0, 0, YELLOW},
    {OUTRUN_2_SP_SDX_SBMB_REVA, "Outrun 2 SP SDX Rev A", "outrun2-rev-a", "DVP-0015A", "SBMB", "2006", "800x480", WORKING, SEGA_TYPE_3, DRIVING, 800, 480, GROUP_OUTRUN, 0, 1, 1, 0, 0, 0, YELLOW},
    {OUTRUN_2_SP_SDX_SBMB_REVA_TEST, "Outrun 2 SP SDX Rev A", "outrun2-rev-a", "DVP-0015A", "SBMB", "2006", "800x480", WORKING, SEGA_TYPE_3, DRIVING, 800, 480, GROUP_OUTRUN_TEST, 0, 1, 1, 0, 0, 0, YELLOW},
    {OUTRUN_2_SP_SDX_SBMB_REVA_TEST2, "Outrun 2 SP SDX Rev A", "outrun2-rev-a", "DVP-0015A", "SBMB", "2006", "800x480", WORKING, SEGA_TYPE_3, DRIVING, 800, 480, GROUP_OUTRUN_TEST, 0, 1, 1, 0, 0, 0, YELLOW},
    {PRIMEVAL_HUNT_SBPP, "Primeval Hunt", "ph", "DVP-0048A", "SBPP", "2008", "640x480", WORKING, SEGA_TYPE_3, SHOOTING, 640, 480, -1, 0, 0, 0, 0, 0, 0, RED},
    {QUIZ_AXA_SBMS, "Network Taisen Quiz Answer x Answer (SBMS 1.30)", "axa", "DVP-0025H", "SBMS", "", "1024x768", WORKING, SEGA_TYPE_3, MAHJONG, 1024, 768, -1, 0, 0, 0, 0, 0, 1, YELLOW},
    {QUIZ_AXA_SBUR_LIVE, "Network Taisen Quiz Answer x Answer Live! (SBUR 3.530)", "axalive", "DVP-0087D", "SBUR", "", "1024x768", WORKING, SEGA_TYPE_3, MAHJONG, 1024, 768, -1, 0, 0, 0, 0, 0, 1, YELLOW},
    {RAMBO_SBQL, "Rambo", "rambo", "DVP-0069", "SBQL", "2008", "640x480, 1280x768", WORKING, SEGA_TYPE_3, SHOOTING, 1280, 768, GROUP_RAMBO, 0, 0, 0, 0, 0, 0, REDEX},
    {RAMBO_SBSS_CHINA, "Rambo", "rambo-cn", "DVP-0078", "SBSS", "2008", "640x480, 1280x768", WORKING, SEGA_TYPE_3, SHOOTING, 1280, 768, GROUP_RAMBO, 0, 0, 0, 0, 0, 0, REDEX},
    {DEAD_HEAT_US, "Dead Heat", "deadheat", "US DRIVE", "ES1", "2011", "1360x768", WORKING, SEGA_TYPE_3, DRIVING, 1360, 768, GROUP_DEAD_HEAT, 0, 0, 0, 0, 0, 0, YELLOW},
    {GAELCO_TUNING_RACE, "Gaelco Championship Tuning Race", "gaelcotuning", "", "GAELCO", "2005", "720x540", WORKING, SEGA_TYPE_3, DRIVING, 720, 540, GROUP_GAELCO, 0, 0, 0, 0, 0, 0, YELLOW},
    {RING_RIDERS, "Ring Riders", "ringriders", "", "GAELCO", "2004", "640x480", WORKING, SEGA_TYPE_3, DRIVING, 640, 480, GROUP_GAELCO, 0, 0, 0, 0, 0, 0, YELLOW},
    {CRUISN_BLAST, "Cruis'n Blast", "cruisnblast", "1.25", "RAW THRILLS", "2017", "1360x768", WORKING, SEGA_TYPE_3, DRIVING, 1360, 768, -1, 0, 0, 0, 0, 0, 0, YELLOW},
    {TOKYO_COP, "Tokyo Cop", "tokyocop", "", "GAELCO", "2003", "640x480", WORKING, SEGA_TYPE_3, DRIVING, 640, 480, GROUP_GAELCO, 0, 0, 0, 0, 0, 0, YELLOW},
    {DEAD_HEAT_RIDERS, "Dead Heat Riders", "deadheatriders", "DH RIDERS", "N2", "2013", "1360x768", WORKING, SEGA_TYPE_3, DRIVING, 1360, 768, GROUP_DEAD_HEAT, 0, 0, 0, 0, 0, 0, YELLOW},
    {MAXIMUM_HEAT_3D, "Maximum Heat 3D", "maxheat3d", "US DRIVE", "ES1", "2011", "1360x768", WORKING, SEGA_TYPE_3, DRIVING, 1360, 768, GROUP_DEAD_HEAT, 0, 0, 0, 0, 0, 0, YELLOW},
    {NIRIN, "Nirin", "nirin", "NRN100", "ES1", "2009", "1360x768", WORKING, SEGA_TYPE_3, DRIVING, 1360, 768, GROUP_DEAD_HEAT, 0, 0, 0, 0, 0, 0, YELLOW},
    {WANGAN_MIDNIGHT_MT3, "Wangan Midnight Maximum Tune 3", "mt3", "", "N2", "2007", "640x480", WORKING, SEGA_TYPE_3, DRIVING, 640, 480, GROUP_DEAD_HEAT, 0, 0, 0, 0, 0, 0, YELLOW},
    {WANGAN_MIDNIGHT_MT3DX, "Wangan Midnight Maximum Tune 3DX+", "mt3dx", "", "N2", "2008", "640x480", WORKING, SEGA_TYPE_3, DRIVING, 640, 480, GROUP_DEAD_HEAT, 0, 0, 0, 0, 0, 0, YELLOW},
    {R_TUNED_SBQW, "R-Tuned: Ultimate Street Racing", "r-tuned", "DVP-0060", "SBQW", "2008", "640x480", WORKING, SEGA_TYPE_3, DRIVING, 640, 480, -1, 0, 1, 0, 1, 0, 0, YELLOW},
    {SEGABOOT_2_4, "Segaboot 2.4", "segaboot-24", "", "", "", "", WORKING, SEGA_TYPE_3, DIGITAL, 640, 480, -1, 0, 0, 0, 0, 0, 0, YELLOW},
    {SEGABOOT_2_4_SYM, "Segaboot 2.4 with symbols", "segaboot-24-sym", "", "", "", "", WORKING, SEGA_TYPE_3, DIGITAL, 640, 480, -1, 0, 0, 0, 0, 0, 0, YELLOW},
    {SEGA_RACE_TV_SBPF, "SEGA Race TV", "srtv", "DVP-0044", "SBPF", "2008", "640x480", WORKING, SEGA_TYPE_3, DRIVING, 640, 480, -1, 0, 1, 0, 0, 0, 0, YELLOW},
    {THE_HOUSE_OF_THE_DEAD_4_SBLC_REVA, "The House of the Dead 4 Rev A", "hod4-rev-a", "DVP-0003A", "SBLC", "2005", "640x480, 1280x768", WORKING, SEGA_TYPE_3, SHOOTING, 1280, 768, GROUP_HOD4, 0, 0, 0, 0, 0, 0, YELLOW},
    {THE_HOUSE_OF_THE_DEAD_4_SBLC_REVA_TEST, "The House of the Dead 4 Rev A Test", "hod4-rev-a", "DVP-0003A", "SBLC", "2005", "640x480, 1280x768", WORKING, SEGA_TYPE_3, SHOOTING, 1280, 768, GROUP_HOD4_TEST, 0, 0, 0, 0, 0, 0, YELLOW},
    {THE_HOUSE_OF_THE_DEAD_4_SBLC_REVB, "The House of the Dead 4 Rev B", "hod4-rev-b", "DVP-0003B", "SBLC", "2005", "640x480, 1280x768", WORKING, SEGA_TYPE_3, SHOOTING, 1280, 768, GROUP_HOD4, 0, 0, 0, 0, 0, 0, YELLOW},
    {THE_HOUSE_OF_THE_DEAD_4_SBLC_REVB_TEST, "The House of the Dead 4 Rev B Test", "hod4-rev-b", "DVP-0003B", "SBLC", "2005", "640x480, 1280x768", WORKING, SEGA_TYPE_3, SHOOTING, 1280, 768, GROUP_HOD4_TEST, 0, 0, 0, 0, 0, 0, YELLOW},
    {THE_HOUSE_OF_THE_DEAD_4_SBLC_REVC, "The House of the Dead 4 Rev C", "hod4-rev-c", "DVP-0003C", "SBLC", "2005", "640x480, 1280x768", WORKING, SEGA_TYPE_3, SHOOTING, 1280, 768, GROUP_HOD4, 0, 0, 0, 0, 0, 0, YELLOW},
    {THE_HOUSE_OF_THE_DEAD_4_SBLC_REVC_TEST, "The House of the Dead 4 Rev C Test", "hod4-rev-c", "DVP-0003C", "SBLC", "2005", "640x480, 1280x768", WORKING, SEGA_TYPE_3, SHOOTING, 1280, 768, GROUP_HOD4_TEST, 0, 0, 0, 0, 0, 0, YELLOW},
    {THE_HOUSE_OF_THE_DEAD_4_SPECIAL_SBLS, "The House of the Dead 4 Special", "hod4-sp", "DVP-0010", "SBLS", "2006", "1024x768", WORKING, SEGA_TYPE_3, SHOOTING, 1024, 768, GROUP_HOD4_SP, 1, 0, 0, 0, 0, 0, YELLOW},
    {THE_HOUSE_OF_THE_DEAD_4_SPECIAL_SBLS_TEST, "The House of the Dead 4 Special", "hod4-sp", "DVP-0010", "SBLS", "2006", "1024x768", WORKING, SEGA_TYPE_3, SHOOTING, 1024, 768, GROUP_HOD4_SP_TEST, 1, 0, 0, 0, 0, 0, YELLOW},
    {THE_HOUSE_OF_THE_DEAD_4_SPECIAL_SBLS_REVB, "The House of the Dead 4 Special Rev B", "hod4-sp-rev-b", "DVP-0010B", "SBLS", "2006", "1024x768", WORKING, SEGA_TYPE_3, SHOOTING, 1024, 768, GROUP_HOD4_SP, 1, 0, 0, 0, 0, 0, YELLOW},
    {THE_HOUSE_OF_THE_DEAD_4_SPECIAL_SBLS_REVB_TEST, "The House of the Dead 4 Special Rev B", "hod4-sp-rev-b", "DVP-0010B", "SBLS", "2006", "1024x768", WORKING, SEGA_TYPE_3, SHOOTING, 1024, 768, GROUP_HOD4_SP_TEST, 1, 0, 0, 0, 0, 0, YELLOW},
    {THE_HOUSE_OF_THE_DEAD_EX_SBRC, "Ai Sareruyori Ai Shitai: The House of the Dead EX", "hod-ex", "DVP-0063", "SBRC", "2008", "640x480, 1280x768", WORKING, SEGA_TYPE_3, SHOOTING, 1360, 768, -1, 0, 0, 0, 0, 0, 0, YELLOW},
    {THE_HOUSE_OF_THE_DEAD_EX_SBRC_TEST, "Ai Sareruyori Ai Shitai: The House of the Dead EX", "hod-ex", "DVP-0063", "SBRC", "2008", "640x480, 1280x768", WORKING, SEGA_TYPE_3, SHOOTING, 1360, 768, -1, 0, 0, 0, 0, 0, 0, YELLOW},
    {TOO_SPICY_SBMV, "Too Spicy", "2spicy", "DVP-0027A", "SBMV", "2007", "640x480, 1280x768", WORKING, SEGA_TYPE_3, SHOOTING, 1280, 768, -1, 0, 0, 0, 0, 0, 0, RED},
    {TOO_SPICY_SBMV_TEST, "Too Spicy", "2spicy", "DVP-0027A", "SBMV", "2007", "640x480, 1280x768", WORKING, SEGA_TYPE_3, SHOOTING, 1280, 768, -1, 0, 0, 0, 0, 0, 0, RED},
    {VIRTUA_FIGHTER_5_SBLM, "Virtua Fighter 5", "vf5", "DVP-0008", "SBLM", "2005", "1280x768", WORKING, SEGA_TYPE_3, DIGITAL, 1280, 768, GROUP_VF5, 0, 0, 0, 1, 0, 0, YELLOW},
    {VIRTUA_FIGHTER_5_SBLM_EXPORT, "Virtua Fighter 5 Export", "vf5-exp", "DVP-0043", "SBLM", "2005", "1280x768", WORKING, SEGA_TYPE_3, DIGITAL, 1280, 768, GROUP_VF5, 0, 0, 0, 0, 0, 0, YELLOW},
    {VIRTUA_FIGHTER_5_FINAL_SHOWDOWN_SBUV_REVA, "Virtua Fighter 5 Final Showdown REV A", "vf5-fs-rev-a", "DVP-5019A", "SBUV", "2010", "1280x768", WORKING, SEGA_TYPE_3, DIGITAL, 1280, 768, GROUP_VF5, 0, 0, 0, 1, 0, 0, YELLOW},
    {VIRTUA_FIGHTER_5_FINAL_SHOWDOWN_SBXX_REVB, "Virtua Fighter 5 Final Showdown REV B", "vf5-fs-rev-b", "DVP-5020", "SBXX", "2010", "1280x768", WORKING, SEGA_TYPE_3, DIGITAL, 1280, 768, GROUP_VF5, 0, 0, 0, 1, 0, 0, YELLOW},
    {VIRTUA_FIGHTER_5_FINAL_SHOWDOWN_SBXX_REVB_6000, "Virtua Fighter 5 Final Showdown REV B ver 6.0000", "vf5-fs-rev-b-6000", "DVP-5020", "SBXX", "2010", "1280x768", WORKING, SEGA_TYPE_3, DIGITAL, 1280, 768, GROUP_VF5, 0, 0, 0, 1, 0, 0, YELLOW},
    {VIRTUA_FIGHTER_5_SBQU_R, "Virtua Fighter 5 R", "vf5-r", "DVP-XXXX", "SBQU", "2008", "1280x768", WORKING, SEGA_TYPE_3, DIGITAL, 1280, 768, GROUP_VF5, 0, 0, 0, 1, 0, 0, YELLOW},
    {VIRTUA_FIGHTER_5_SBQU_R_REVD, "Virtua Fighter 5 R Rev D", "vf5-r-rev-d", "DVP-XXXX", "SBQU", "2008", "1280x768", WORKING, SEGA_TYPE_3, DIGITAL, 1280, 768, GROUP_VF5, 0, 0, 0, 1, 0, 0, YELLOW},
    {VIRTUA_FIGHTER_5_SBQU_R_REVG, "Virtua Fighter 5 R Rev G", "vf5-r-rev-g", "DVP-XXXX", "SBQU", "2008", "1280x768", WORKING, SEGA_TYPE_3, DIGITAL, 1280, 768, GROUP_VF5, 0, 0, 0, 1, 0, 0, YELLOW},
    {VIRTUA_FIGHTER_5_SBQU_REVA, "Virtua Fighter 5 Rev A", "vf5-rev-a", "DVP-0008A", "SBLM", "2005", "1280x768", WORKING, SEGA_TYPE_3, DIGITAL, 1280, 768, GROUP_VF5, 0, 0, 0, 1, 0, 0, YELLOW},
    {VIRTUA_FIGHTER_5_SBQU_REVB, "Virtua Fighter 5 Rev B", "vf5-rev-b", "DVP-0008B", "SBLM", "2005", "1280x768", WORKING, SEGA_TYPE_3, DIGITAL, 1280, 768, GROUP_VF5, 0, 0, 0, 1, 0, 0, YELLOW},
    {VIRTUA_FIGHTER_5_SBQU_REVE, "Virtua Fighter 5 Rev E (Public Version C)", "vf5-rev-e", "DVP-0008E", "SBLM", "2005", "1280x768", WORKING, SEGA_TYPE_3, DIGITAL, 1280, 768, GROUP_VF5, 0, 0, 0, 1, 0, 0, YELLOW},
    {VIRTUA_TENNIS_3_SBKX, "Virtua Tennis 3", "vt3", "DVP-0005", "SBKX", "2006", "640x480, 1360x768", WORKING, SEGA_TYPE_3, DIGITAL, 1360, 768, GROUP_VT3, 0, 0, 0, 1, 0, 0, YELLOW},
    {VIRTUA_TENNIS_3_SBKX_TEST, "Virtua Tennis 3", "vt3", "DVP-0005", "SBKX", "2006", "640x480, 1360x768", WORKING, SEGA_TYPE_3, DIGITAL, 1360, 768, GROUP_VT3_TEST, 0, 0, 0, 1, 0, 0, YELLOW},
    {VIRTUA_TENNIS_3_SBKX_REVA, "Virtua Tennis 3 Rev A", "vt3-rev-a", "DVP-0005A", "SBKX", "2006", "640x480, 1360x768", WORKING, SEGA_TYPE_3, DIGITAL, 1360, 768, GROUP_VT3, 0, 0, 0, 1, 0, 0, YELLOW},
    {VIRTUA_TENNIS_3_SBKX_REVA_TEST, "Virtua Tennis 3 Rev A", "vt3-rev-a", "DVP-0005A", "SBKX", "2006", "640x480, 1360x768", WORKING, SEGA_TYPE_3, DIGITAL, 1360, 768, GROUP_VT3_TEST, 0, 0, 0, 1, 0, 0, YELLOW},
    {VIRTUA_TENNIS_3_SBKX_REVB, "Virtua Tennis 3 Rev B", "vt3-rev-b", "DVP-0005B", "SBKX", "2006", "640x480, 1360x768", WORKING, SEGA_TYPE_3, DIGITAL, 1360, 768, GROUP_VT3, 0, 0, 0, 1, 0, 0, YELLOW},
    {VIRTUA_TENNIS_3_SBKX_REVB_TEST, "Virtua Tennis 3 Rev B", "vt3-rev-b", "DVP-0005B", "SBKX", "2006", "640x480, 1360x768", WORKING, SEGA_TYPE_3, DIGITAL, 1360, 768, GROUP_VT3_TEST, 0, 0, 0, 1, 0, 0, YELLOW},
    {VIRTUA_TENNIS_3_SBKX_REVC, "Virtua Tennis 3 Rev C", "vt3-rev-c", "DVP-0005C", "SBKX", "2006", "640x480, 1360x768", WORKING, SEGA_TYPE_3, DIGITAL, 1360, 768, GROUP_VT3, 0, 0, 0, 1, 0, 0, YELLOW},
    {VIRTUA_TENNIS_3_SBKX_REVC_TEST, "Virtua Tennis 3 Rev C", "vt3-rev-c", "DVP-0005C", "SBKX", "2006", "640x480, 1360x768", WORKING, SEGA_TYPE_3, DIGITAL, 1360, 768, GROUP_VT3_TEST, 0, 0, 0, 1, 0, 0, YELLOW},
};

const GameData *getGameData(uint32_t elf_crc)
{
    for (size_t i = 0; i < sizeof(gameData) / sizeof(gameData[0]); ++i)
    {
        if (gameData[i].crc32 == elf_crc)
        {
            return &gameData[i];
        }
    }
    return NULL;
}

size_t gameDataCount(void)
{
    return sizeof(gameData) / sizeof(gameData[0]);
}

const GameData *gameDataAt(size_t index)
{
    return index < gameDataCount() ? &gameData[index] : NULL;
}

// The servo board: emulated (hardware/lindbergh/driveBoard.c) or Initial D's feedback board (patching/patch.c)
int gameDataHasServoBoard(const GameData *game)
{
    int group = game->gameGroup;
    return game->emulateDriveboard || group == GROUP_OUTRUN || group == GROUP_OUTRUN_TEST || group == GROUP_HUMMER ||
           group == GROUP_ID4_EXP || group == GROUP_ID4_JAP || group == GROUP_ID5 || game->crc32 == SEGA_RACE_TV_SBPF ||
           game->crc32 == R_TUNED_SBQW;
}

// Force feedback the loader gives a wheel: the servo board's, the Kickback board's of the Namco games (but Nirin's
// motorbike, hardware/namco/deadHeatIo.c), the motor outputs of the Gaelco boards (hardware/gaelco/gaelcoIo.c),
// Cruis'n Blast's wheel motor (hardware/rawthrills/cruisnBlast.c)
int gameDataHasFfb(const GameData *game)
{
    if (game->gameGroup == GROUP_DEAD_HEAT)
        return game->crc32 != NIRIN;
    if (game->gameGroup == GROUP_GAELCO || game->crc32 == CRUISN_BLAST)
        return 1;
    return gameDataHasServoBoard(game);
}

// A link between cabinets the loader sets up from [Network]: ID_IP_SEAT_1 and 2 (Initial D 4 Export, Initial D 5
// Export 2.0), OR2_IPADDRESS (OutRun 2), IP_CAB1 to 4 (Hummer, R-Tuned, Nirin, and Harley on Linux only: patchNetwork.c's
// inet_aton), 2SPICY_IP_CAB1 and 2, SRTV_IPADDRESS, Cruis'n Blast's machine ID (LINK_ID)
int gameDataHasLink(const GameData *game)
{
    switch (game->crc32)
    {
        case INITIALD_4_EXP_SBNK_REVB:
        case INITIALD_4_EXP_SBNK_REVC:
        case INITIALD_4_EXP_SBNK_REVD:
        case INITIALD_5_EXP20_SBTS:
        case INITIALD_5_EXP20_SBTS_REVA:
        case R_TUNED_SBQW:
        case SEGA_RACE_TV_SBPF:
        case TOO_SPICY_SBMV:
        case CRUISN_BLAST:
            return 1;
        case HARLEY_DAVIDSON_SBRG:
#ifdef __linux__
            return 1;
#else
            return 0;
#endif
        default:
            // Namco's Dead Heat engine (Dead Heat, Maximum Heat 3D, Dead Heat Riders, Maximum Tune 3 and 3DX+): its
            // multicast group between cabinets, or between the copies on one PC; Nirin's UDP to each IP_CAB address.
            // Gaelco's: Tuning Race's and Ring Riders' broadcasts (their data read by SIGIO), Tokyo Cop's TCP, set in
            // their test menus (Ring Riders by itself)
            return game->gameGroup == GROUP_OUTRUN || game->gameGroup == GROUP_HUMMER ||
                   game->gameGroup == GROUP_DEAD_HEAT || game->gameGroup == GROUP_GAELCO;
    }
}
