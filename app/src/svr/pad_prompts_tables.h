// Made from the recomp's src/pad_icons_tables.h: the button pictures (hashes of the levels as the GPU reads them) and the
// places of their buttons. Included by pad_prompts.cpp, inside its namespace.

constexpr Stamp kFontPage[] = {
    {1, 0, 55, 56, X}, {57, 0, 55, 56, Y}, {113, 0, 55, 56, B},
    {169, 0, 55, 56, A}, {0, 56, 58, 56, Back}, {59, 56, 58, 56, Start},
    {178, 56, 57, 56, Guide}, {0, 112, 52, 56, L2}, {53, 112, 52, 56, R2},
    {106, 112, 70, 56, L1}, {177, 112, 70, 56, R1}, {0, 168, 61, 56, LStick},
    {62, 168, 60, 56, RStick}, {176, 168, 59, 56, L3}, {198, 224, 58, 56, R3},
    {0, 224, 58, 56, LStick}, {119, 224, 51, 56, LStick},
};
constexpr Stamp kFontPage40[] = {
    {1, 0, 55, 56, X}, {57, 0, 55, 56, Y}, {113, 0, 55, 56, B},
    {169, 0, 55, 56, A}, {0, 56, 58, 56, Back}, {59, 56, 58, 56, Start},
    {178, 56, 57, 56, Guide}, {0, 112, 39, 56, L2}, {40, 112, 41, 56, R2},
    {82, 112, 82, 56, L1}, {165, 112, 82, 56, R1}, {0, 168, 61, 56, LStick},
    {62, 168, 60, 56, RStick}, {176, 168, 59, 56, L3}, {198, 224, 58, 56, R3},
    {0, 224, 58, 56, LStick}, {119, 224, 51, 56, LStick},
};
constexpr Stamp kFontPage512[] = {
    {1, 0, 55, 56, X}, {57, 0, 55, 56, Y}, {113, 0, 55, 56, B},
    {169, 0, 55, 56, A}, {0, 56, 58, 56, Back}, {59, 56, 58, 56, Start},
    {178, 56, 57, 56, Guide}, {0, 112, 52, 56, L2}, {53, 112, 52, 56, R2},
    {106, 112, 70, 56, L1}, {177, 112, 70, 56, R1}, {0, 168, 61, 56, LStick},
    {62, 168, 60, 56, RStick}, {176, 168, 59, 56, L3}, {198, 224, 58, 56, R3},
    {0, 224, 58, 56, LStick}, {119, 224, 51, 56, LStick}, {24, 304, 36, 26, LabelL, kOver},
    {102, 304, 36, 26, LabelL, kOver}, {180, 304, 36, 26, LabelL, kOver}, {24, 380, 36, 26, LabelL, kOver},
    {102, 380, 36, 26, LabelL, kOver}, {180, 380, 36, 26, LabelL, kOver}, {24, 456, 36, 26, LabelL, kOver},
    {102, 456, 36, 26, LabelL, kOver}, {180, 456, 36, 26, LabelL, kOver}, {282, 24, 36, 26, LabelR, kOver},
    {360, 24, 36, 26, LabelR, kOver}, {438, 24, 36, 26, LabelR, kOver}, {282, 100, 36, 26, LabelR, kOver},
    {360, 100, 36, 26, LabelR, kOver}, {438, 100, 36, 26, LabelR, kOver}, {282, 176, 36, 26, LabelR, kOver},
    {360, 176, 36, 26, LabelR, kOver}, {438, 176, 36, 26, LabelR, kOver},
};
constexpr Stamp kTipController[] = {
    {585, 165, 24, 24, Y, kOver}, {609, 185, 24, 24, B, kOver}, {588, 205, 24, 24, A, kOver},
    {564, 183, 24, 24, X, kOver}, {493, 180, 34, 34, Guide, kOver}, {469, 189, 18, 16, Back, kOver},
    {533, 189, 18, 16, Start, kOver},
};
constexpr Stamp kController[] = {
    {87, 29, 9, 11, Y, kOver}, {94, 37, 9, 11, B, kOver}, {88, 45, 9, 11, A, kOver},
    {80, 36, 9, 11, X, kOver}, {58, 35, 12, 14, Guide, kOver}, {51, 38, 6, 8, Back, kOver},
    {71, 38, 6, 8, Start, kOver},
};
constexpr Stamp kControllerWide[] = {
    {177, 11, 17, 15, Y, kOver}, {192, 23, 17, 15, B, kOver}, {179, 35, 17, 15, A, kOver},
    {163, 22, 17, 15, X, kOver}, {116, 19, 24, 22, Guide, kOver}, {101, 26, 12, 9, Back, kOver},
    {142, 26, 12, 9, Start, kOver},
};
constexpr Stamp kTipSticks[] = {
    {598, 119, 56, 56, LStick, kOver}, {704, 119, 56, 56, RStick, kOver}, {624, 395, 50, 54, LStick, kOver},
    {674, 395, 50, 54, RStick, kOver},
};
constexpr Stamp kTipStop[] = {
    {637, 344, 31, 27, B, kOver}, {629, 370, 48, 45, RStick, kOver},
};
constexpr Stamp kPrompt0[] = {{0, 0, 32, 32, A}};  // small A
constexpr Stamp kPrompt1[] = {{0, 0, 32, 32, X}};  // small X
constexpr Stamp kPrompt2[] = {{0, 0, 32, 32, B}};  // small B
constexpr Stamp kPrompt3[] = {{10, 2, 46, 51, A}};  // big A
constexpr Stamp kPrompt4[] = {{10, 2, 46, 51, B}};  // big B
constexpr Stamp kPrompt5[] = {{10, 2, 46, 51, Y}};  // big Y
constexpr Stamp kPrompt6[] = {{10, 2, 46, 51, X}};  // big X
constexpr Stamp kPrompt7[] = {{134, 13, 74, 37, L1}, {232, 0, 42, 64, L2}};  // store finisher prompt
constexpr Stamp kPrompt8[] = {{123, 13, 74, 37, L1}, {221, 0, 40, 64, L2}};  // store finisher prompt
constexpr Stamp kPrompt9[] = {{147, 0, 74, 32, L1}};  // finisher prompt
constexpr Stamp kPrompt10[] = {{140, 0, 68, 32, L1}};  // finisher prompt
constexpr Stamp kPrompt11[] = {{97, 0, 74, 32, L1}};  // rope break prompt
constexpr Stamp kPrompt12[] = {{158, 0, 70, 32, L1}};  // rope break prompt
constexpr Stamp kPrompt13[] = {{75, 0, 74, 32, L1}};  // complain prompt
constexpr Stamp kPrompt14[] = {{91, 0, 74, 32, L1}};  // complain prompt
constexpr Stamp kPrompt15[] = {{2, 2, 62, 62, RStick}, {188, 2, 62, 62, RStick}};  // right stick prompt
constexpr Stamp kPrompt16[] = {{2, 2, 62, 62, RStick}, {188, 2, 62, 62, RStick}};  // right stick prompt
constexpr Stamp kPrompt17[] = {{99, 0, 29, 56, R2}, {42, 34, 55, 30, L2}};  // reversal prompt
constexpr Stamp kPrompt18[] = {{99, 0, 29, 56, R2}, {42, 34, 55, 30, L2}};  // reversal prompt
constexpr Stamp kPrompt19[] = {{2, 2, 60, 60, RStick}, {66, 2, 60, 60, LStick}};  // sticks prompt
constexpr Stamp kPrompt20[] = {{2, 2, 60, 60, RStick}, {66, 2, 60, 60, LStick}};  // sticks prompt
constexpr Stamp kPrompt21[] = {{1, 2, 30, 60, RStick, kFill}, {33, 2, 30, 60, LStick, kFill}};  // sweet spot prompt
constexpr Stamp kPrompt22[] = {{1, 2, 30, 60, RStick, kFill}, {33, 2, 30, 60, LStick, kFill}};  // sweet spot prompt
constexpr Stamp kPrompt23[] = {{46, 1, 66, 31, Back}};  // stamina prompt
constexpr Stamp kPrompt24[] = {{141, 1, 64, 31, Back}};  // stamina prompt
constexpr Stamp kPrompt25[] = {{44, 0, 22, 31, L2}, {87, 0, 23, 31, R2}};  // door prompt
constexpr Stamp kPrompt26[] = {{57, 0, 20, 30, L2}, {98, 0, 21, 30, R2}};  // door prompt
constexpr Stamp kPrompt27[] = {{27, 5, 74, 54, R1}};  // CAS RB
constexpr Stamp kPrompt28[] = {{4, 0, 56, 64, X}};  // CAS X
constexpr Picture kPictures[] = {
    {256, 512, 0xB43FC5CABCE7B3D4ull, Picture::kFont, kFontPage},
    {256, 512, 0xCB935074DC8DF88Cull, Picture::kFont, kFontPage40},
    {512, 512, 0x1FD8A58C1860239Eull, Picture::kFont, kFontPage512},
    {1024, 1024, 0xFF91A2F2D53B4E15ull, Picture::kPlay, kTipController, {2, 0, 0, 316, 104, 392, 268}},
    {1024, 1024, 0xA5C7FA6BD8A99948ull, Picture::kPlay, kTipSticks},
    {1024, 1024, 0x04F68D9B3D94B584ull, Picture::kPlay, kTipStop},
    {128, 128, 0x5223C826224AE1C7ull, Picture::kPlay, kController, {1, 0, 256, 0, 0, 128, 128}},
    {128, 128, 0xA687B3F202B36AFFull, Picture::kPlay, {}, {1, 128, 256, 0, 0, 128, 128}},  // its outline, not chosen
    {256, 128, 0x31541002B612089Eull, Picture::kPlay, kControllerWide, {1, 0, 0, 0, 0, 256, 128}},
    {256, 128, 0x99A9E0FC4A15ADD5ull, Picture::kPlay, {}, {1, 0, 128, 0, 0, 256, 128}},  // its outline (the game tints it)
    {32, 32, 0xA03AFF08E78025F3ull, Picture::kFont, kPrompt0},
    {32, 32, 0x06DD722F2D2F08F2ull, Picture::kFont, kPrompt1},
    {32, 32, 0x8ABC12A5D74F3899ull, Picture::kFont, kPrompt2},
    {64, 64, 0x91E06F38282AAA39ull, Picture::kFont, kPrompt3},
    {64, 64, 0x700725B4CCC2D316ull, Picture::kFont, kPrompt4},
    {64, 64, 0xE14B3800FF79DFBCull, Picture::kFont, kPrompt5},
    {64, 64, 0x274F22D988A09D69ull, Picture::kFont, kPrompt6},
    {512, 64, 0xACED899F946BB388ull, Picture::kPlay, kPrompt7},
    {512, 64, 0x79BC1A6B7F463B43ull, Picture::kPlay, kPrompt8},
    {512, 32, 0x01EF25DC8D5D8E0Aull, Picture::kPlay, kPrompt9},
    {512, 32, 0x8DF1AD0E5640345Cull, Picture::kPlay, kPrompt10},
    {512, 32, 0xE63CD87586FE21E9ull, Picture::kPlay, kPrompt11},
    {512, 32, 0xEAEAC915A8C7BC6Bull, Picture::kPlay, kPrompt12},
    {512, 32, 0xE1D77155D1E2722Full, Picture::kPlay, kPrompt13},
    {512, 32, 0x26F9532ED1BD408Aull, Picture::kPlay, kPrompt14},
    {256, 128, 0xB3774CB7D167BE5Eull, Picture::kPlay, kPrompt15},
    {256, 128, 0x77E1DE00A1C1071Aull, Picture::kPlay, kPrompt16},
    {128, 64, 0xA6432E40BDC23D5Cull, Picture::kPlay, kPrompt17},
    {128, 64, 0x21DAA132FE190537ull, Picture::kPlay, kPrompt18},
    {128, 128, 0xCAD07E10ED0B41E2ull, Picture::kPlay, kPrompt19},
    {128, 128, 0xACF66B64E12E1DC2ull, Picture::kPlay, kPrompt20},
    {256, 64, 0xA7804AB6414333A7ull, Picture::kPlay, kPrompt21},
    {256, 64, 0x429611D68C8266C9ull, Picture::kPlay, kPrompt22},
    {256, 64, 0x4923B6F0DCEDFD5Bull, Picture::kPlay, kPrompt23},
    {256, 64, 0x2A9305FC4269657Cull, Picture::kPlay, kPrompt24},
    {128, 64, 0xDFD2E20C369382E3ull, Picture::kPlay, kPrompt25},
    {128, 64, 0x61284CC6B6CE51B0ull, Picture::kPlay, kPrompt26},
    {128, 64, 0x6B4E01C6DE65F694ull, Picture::kMenu, kPrompt27},
    {64, 64, 0xEFDCBBDA58265B88ull, Picture::kMenu, kPrompt28},
};
