#ifndef FA18_GAME_GAME_VARS_H
#define FA18_GAME_GAME_VARS_H

/* Game variables, by 64 KB page of RAM. Each struct names the variables the code
 * touches (docs from globals.h) and is read and written as native_game_image. */

#include "game/record.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/model_data.h"
#include "audio/audio_records.h"

/* Game variables in the 64 KB page at $000000, one field per address the code reads or writes. */
#define Vars_00_base 0x000000u
typedef struct GAME_PACKED Vars_00 {
    uint8_t unknown_00[25856];
    uint16_t var_006500; /* +6500 */
    uint32_t var_006502; /* +6502 */
    uint8_t unknown_6506[254];
    uint32_t var_006604; /* +6604 */
    uint8_t unknown_6608[248];
    uint16_t var_006700; /* +6700 */
    uint8_t unknown_6702[5];
    uint8_t var_006707; /* +6707 */
} Vars_00;
GAME_RECORD_SIZE(Vars_00, 0x6708);
GAME_FIELD_AT(Vars_00, var_006500, var_006500, 0x6500);
GAME_FIELD_AT(Vars_00, var_006502, var_006502, 0x6502);
GAME_FIELD_AT(Vars_00, var_006604, var_006604, 0x6604);
GAME_FIELD_AT(Vars_00, var_006700, var_006700, 0x6700);
GAME_FIELD_AT(Vars_00, var_006707, var_006707, 0x6707);







/* The game's variables and tables, in address order from $C00000 to $C7FFFF. */
typedef struct GAME_PACKED GameData {
    /* $C00000 */
    uint8_t at_C00000[29320]; /* +0 */
    uint32_t random_seed; /* +7288: long: 31-bit shift register */
    uint8_t unknown_C0728C[3416];
    uint8_t at_C07FE4[44]; /* +7FE4 */
    uint16_t menu_file_ready; /* +8010: word gate checked before the source file open */
    uint8_t at_C08012[11]; /* +8012 */
    uint8_t at_C0801D[11]; /* $C0801D */
    uint8_t menu_file_name[148]; /* $C08028 */
    uint16_t wheel_table_1[16]; /* +80BC */
    uint16_t wheel_table_2[16]; /* +80DC */
    uint16_t wheel_table_3[28]; /* +80FC */
    uint32_t keyboard_release_handle; /* +8134 */
    uint8_t unknown_C08138[36];
    uint32_t keyboard_input_handle; /* +815C */
    uint8_t unknown_C08160[34];
    uint16_t raw_key_latch; /* +8182 */
    uint8_t unknown_C08184[40];
    union GAME_PACKED { int16_t input_min_x_w[1]; uint8_t input_min_x[2]; }; /* +81AC */
    union GAME_PACKED { int16_t input_min_y_w[1]; uint8_t input_min_y[2]; }; /* +81AE */
    union GAME_PACKED { int16_t input_max_x_w[1]; uint8_t input_max_x[2]; }; /* +81B0 */
    union GAME_PACKED { int16_t input_max_y_w[129]; uint8_t input_max_y[258]; }; /* +81B2 */
    uint8_t * input_max_y_0102[1];
    int16_t input_max_y_0106[2];
    uint8_t * input_max_y_010A[1];
    int16_t input_max_y_010E[1];
    uint8_t * input_max_y_0110[1];
    int16_t input_max_y_0114[1];
    uint8_t * input_max_y_0116[1];
    int16_t input_max_y_011A[1];
    uint8_t * input_max_y_011C[1];
    int16_t input_max_y_0120[1];
    uint8_t * input_max_y_0122[1];
    int16_t input_max_y_0126[1];
    uint8_t * input_max_y_0128[1];
    int16_t input_max_y_012C[1];
    uint8_t * input_max_y_012E[1];
    int16_t input_max_y_0132[1];
    uint8_t * input_max_y_0134[1];
    int16_t input_max_y_0138[1];
    uint8_t * input_max_y_013A[1];
    int16_t input_max_y_013E[1];
    uint8_t * input_max_y_0140[1];
    int16_t input_max_y_0144[1];
    uint8_t * input_max_y_0146[1];
    int16_t input_max_y_014A[1];
    uint8_t * input_max_y_014C[1];
    int16_t input_max_y_0150[1];
    uint8_t * input_max_y_0152[1];
    int16_t input_max_y_0156[1];
    uint8_t * input_max_y_0158[1];
    int16_t input_max_y_015C[1];
    uint8_t * input_max_y_015E[1];
    int16_t input_max_y_0162[2];
    uint8_t * input_max_y_0166[1];
    int16_t input_max_y_016A[1];
    uint8_t * input_max_y_016C[1];
    int16_t input_max_y_0170[3];
    uint8_t * input_max_y_0176[1];
    int16_t input_max_y_017A[2];
    uint8_t * input_max_y_017E[1];
    int16_t input_max_y_0182[2];
    uint8_t * input_max_y_0186[1];
    int16_t input_max_y_018A[2];
    uint8_t * input_max_y_018E[1];
    int16_t input_max_y_0192[5];
    uint8_t * input_max_y_019C[1];
    int16_t input_max_y_01A0[2];
    uint8_t * input_max_y_01A4[1];
    int16_t input_max_y_01A8[3];
    uint8_t * input_max_y_01AE[1];
    int16_t input_max_y_01B2[3];
    uint8_t * input_max_y_01B8[1];
    int16_t input_max_y_01BC[1];
    uint8_t * input_max_y_01BE[1];
    int16_t input_max_y_01C2[8];
    uint8_t * input_max_y_01D2[1];
    int16_t input_max_y_01D6[3];
    uint8_t * input_max_y_01DC[1];
    int16_t input_max_y_01E0[3];
    uint8_t * input_max_y_01E6[1];
    int16_t input_max_y_01EA[2];
    uint8_t * input_max_y_01EE[1];
    int16_t input_max_y_01F2[10];
    uint8_t * input_max_y_0206[1];
    int16_t input_max_y_020A[1];
    uint8_t * input_max_y_020C[1];
    int16_t input_max_y_0210[20];
    uint8_t * input_max_y_0238[1];
    int16_t input_max_y_023C[3];
    uint8_t * input_max_y_0242[1];
    int16_t input_max_y_0246[2];
    uint8_t * input_max_y_024A[1];
    int16_t input_max_y_024E[5];
    uint8_t * input_max_y_0258[1];
    int16_t input_max_y_025C[3];
    uint8_t * input_max_y_0262[1];
    int16_t input_max_y_0266[2];
    uint8_t * input_max_y_026A[1];
    int16_t input_max_y_026E[2];
    uint8_t * input_max_y_0272[1];
    int16_t input_max_y_0276[2];
    uint8_t * input_max_y_027A[1];
    int16_t input_max_y_027E[2];
    uint8_t * input_max_y_0282[1];
    int16_t input_max_y_0286[2];
    uint8_t * input_max_y_028A[1];
    int16_t input_max_y_028E[2];
    uint8_t * input_max_y_0292[1];
    int16_t input_max_y_0296[1];
    uint8_t * input_max_y_0298[1];
    int16_t input_max_y_029C[1];
    uint8_t * input_max_y_029E[1];
    int16_t input_max_y_02A2[1];
    uint8_t * input_max_y_02A4[1];
    int16_t input_max_y_02A8[1];
    uint8_t * input_max_y_02AA[1];
    int16_t input_max_y_02AE[3];
    uint8_t * input_max_y_02B4[1];
    int16_t input_max_y_02B8[19];
    uint16_t max_y_2de[32]; /* $C08490 */
    int16_t static_palette[32]; /* $C084D0 */
    uint16_t fade_palettes[256]; /* $C08510: sixteen rows of sixteen RGB4 colours */
    uint8_t unknown_C08710[8]; /* $C08710 */
    ModelData8 model_data_8; /* $C08718: models in a code gap */
    uint8_t at_C089F0[4440]; /* $C089F0 */
    uint8_t conditions_a[560]; /* $C09B48 */
    uint8_t conditions_b[92]; /* $C09D78 */
    uint8_t * conditions_b_005C[1];
    int16_t conditions_b_0060[4];
    uint8_t * conditions_b_0068[1];
    int16_t conditions_b_006C[4];
    uint8_t * conditions_b_0074[1];
    int16_t conditions_b_0078[2];
    uint8_t * conditions_b_007C[1];
    int16_t conditions_b_0080[3];
    uint8_t * conditions_b_0086[1];
    int16_t conditions_b_008A[3];
    uint8_t * conditions_b_0090[1];
    int16_t conditions_b_0094[1];
    uint8_t * conditions_b_0096[1];
    int16_t conditions_b_009A[1];
    uint8_t * conditions_b_009C[1];
    int16_t conditions_b_00A0[1];
    uint8_t * conditions_b_00A2[1];
    int16_t conditions_b_00A6[2];
    uint8_t * conditions_b_00AA[1];
    int16_t conditions_b_00AE[2];
    uint8_t * conditions_b_00B2[1];
    int16_t conditions_b_00B6[2];
    uint8_t * conditions_b_00BA[1];
    int16_t conditions_b_00BE[50];
    uint8_t * conditions_b_0122[1];
    int16_t conditions_b_0126[3];
    uint8_t * conditions_b_012C[1];
    int16_t conditions_b_0130[3];
    uint8_t * conditions_b_0136[1];
    int16_t conditions_b_013A[3];
    uint8_t * conditions_b_0140[1];
    int16_t conditions_b_0144[5];
    uint8_t * conditions_b_014E[1];
    int16_t conditions_b_0152[3];
    uint8_t * conditions_b_0158[1];
    int16_t conditions_b_015C[2];
    uint8_t * conditions_b_0160[1];
    int16_t conditions_b_0164[19];
    uint8_t * conditions_b_018A[1];
    int16_t conditions_b_018E[3];
    uint8_t * conditions_b_0194[1];
    int16_t conditions_b_0198[2];
    uint8_t * conditions_b_019C[1];
    int16_t conditions_b_01A0[3];
    uint8_t * conditions_b_01A6[1];
    int16_t conditions_b_01AA[1];
    uint8_t * conditions_b_01AC[1];
    int16_t conditions_b_01B0[3];
    uint8_t * conditions_b_01B6[1];
    int16_t conditions_b_01BA[4];
    uint8_t * conditions_b_01C2[1];
    int16_t conditions_b_01C6[3];
    uint8_t * conditions_b_01CC[2];
    int16_t conditions_b_01D4[2];
    uint8_t * conditions_b_01D8[1];
    int16_t conditions_b_01DC[1];
    uint8_t * conditions_b_01DE[2];
    int16_t conditions_b_01E6[7];
    uint8_t * conditions_b_01F4[1];
    int16_t conditions_b_01F8[2];
    uint8_t * conditions_b_01FC[1];
    int16_t conditions_b_0200[2];
    uint8_t * conditions_b_0204[1];
    int16_t conditions_b_0208[1];
    uint8_t * conditions_b_020A[1];
    int16_t conditions_b_020E[1];
    uint8_t * conditions_b_0210[1];
    int16_t conditions_b_0214[3];
    uint8_t * conditions_b_021A[1];
    int16_t conditions_b_021E[2];
    uint8_t * conditions_b_0222[1];
    int16_t conditions_b_0226[2];
    uint8_t * conditions_b_022A[1];
    int16_t conditions_b_022E[6];
    uint8_t * conditions_b_023A[1];
    int16_t conditions_b_023E[1];
    uint8_t * conditions_b_0240[1];
    int16_t conditions_b_0244[2];
    uint8_t * conditions_b_0248[1];
    int16_t conditions_b_024C[3];
    uint8_t * conditions_b_0252[1];
    int16_t conditions_b_0256[6];
    uint8_t * conditions_b_0262[1];
    int16_t conditions_b_0266[7];
    uint8_t * conditions_b_0274[1];
    int16_t conditions_b_0278[3];
    uint8_t * conditions_b_027E[1];
    int16_t conditions_b_0282[5];
    uint8_t * conditions_b_028C[1];
    int16_t conditions_b_0290[3];
    uint8_t * conditions_b_0296[1];
    int16_t conditions_b_029A[1];
    uint8_t * conditions_b_029C[1];
    int16_t conditions_b_02A0[31];
    uint8_t * conditions_b_02DE[1];
    int16_t conditions_b_02E2[2];
    uint8_t * conditions_b_02E6[1];
    int16_t conditions_b_02EA[3];
    uint8_t * conditions_b_02F0[1];
    int16_t conditions_b_02F4[28];
    uint8_t * conditions_b_032C[1];
    int16_t conditions_b_0330[2];
    uint8_t * conditions_b_0334[1];
    int16_t conditions_b_0338[8];
    uint8_t * conditions_b_0348[1];
    int16_t conditions_b_034C[3];
    uint8_t * conditions_b_0352[1];
    int16_t conditions_b_0356[1];
    uint8_t * conditions_b_0358[1];
    int16_t conditions_b_035C[2];
    uint8_t * conditions_b_0360[1];
    int16_t conditions_b_0364[1];
    uint8_t * conditions_b_0366[1];
    int16_t conditions_b_036A[2];
    uint8_t * conditions_b_036E[1];
    int16_t conditions_b_0372[3];
    uint8_t * conditions_b_0378[1];
    int16_t conditions_b_037C[1];
    uint8_t * conditions_b_037E[1];
    int16_t conditions_b_0382[3];
    uint8_t * conditions_b_0388[1];
    int16_t conditions_b_038C[3];
    uint8_t * conditions_b_0392[1];
    int16_t conditions_b_0396[5];
    uint8_t * conditions_b_03A0[1];
    int16_t conditions_b_03A4[3];
    uint8_t * conditions_b_03AA[1];
    int16_t conditions_b_03AE[9];
    uint8_t * conditions_b_03C0[1];
    int16_t conditions_b_03C4[17];
    uint8_t * conditions_b_03E6[1];
    int16_t conditions_b_03EA[3];
    uint8_t * conditions_b_03F0[1];
    int16_t conditions_b_03F4[2];
    uint8_t * conditions_b_03F8[1];
    int16_t conditions_b_03FC[10];
    uint8_t * conditions_b_0410[1];
    int16_t conditions_b_0414[18];
    uint8_t * conditions_b_0438[1];
    int16_t conditions_b_043C[3];
    uint8_t * conditions_b_0442[1];
    int16_t conditions_b_0446[6];
    uint8_t * conditions_b_0452[1];
    int16_t conditions_b_0456[3];
    uint8_t * conditions_b_045C[1];
    int16_t conditions_b_0460[5];
    uint8_t * conditions_b_046A[1];
    int16_t conditions_b_046E[3];
    uint8_t * conditions_b_0474[1];
    int16_t conditions_b_0478[2];
    uint8_t * conditions_b_047C[1];
    int16_t conditions_b_0480[14];
    uint8_t * conditions_b_049C[1];
    int16_t conditions_b_04A0[3];
    uint8_t * conditions_b_04A6[1];
    int16_t conditions_b_04AA[1];
    uint8_t * conditions_b_04AC[1];
    int16_t conditions_b_04B0[3];
    uint8_t * conditions_b_04B6[1];
    int16_t conditions_b_04BA[4];
    uint8_t * conditions_b_04C2[1];
    int16_t conditions_b_04C6[3];
    uint8_t * conditions_b_04CC[2];
    int16_t conditions_b_04D4[2];
    uint8_t * conditions_b_04D8[1];
    int16_t conditions_b_04DC[1];
    uint8_t * conditions_b_04DE[2];
    int16_t conditions_b_04E6[7];
    uint8_t * conditions_b_04F4[1];
    int16_t conditions_b_04F8[2];
    uint8_t * conditions_b_04FC[1];
    int16_t conditions_b_0500[2];
    uint8_t * conditions_b_0504[1];
    int16_t conditions_b_0508[1];
    uint8_t * conditions_b_050A[1];
    int16_t conditions_b_050E[1];
    uint8_t * conditions_b_0510[1];
    int16_t conditions_b_0514[3];
    uint8_t * conditions_b_051A[1];
    int16_t conditions_b_051E[2];
    uint8_t * conditions_b_0522[1];
    int16_t conditions_b_0526[2];
    uint8_t * conditions_b_052A[1];
    int16_t conditions_b_052E[6];
    uint8_t * conditions_b_053A[1];
    int16_t conditions_b_053E[1];
    uint8_t * conditions_b_0540[1];
    int16_t conditions_b_0544[2];
    uint8_t * conditions_b_0548[1];
    int16_t conditions_b_054C[3];
    uint8_t * conditions_b_0552[1];
    int16_t conditions_b_0556[5];
    uint8_t * conditions_b_0560[1];
    int16_t conditions_b_0564[3];
    uint8_t * conditions_b_056A[1];
    int16_t conditions_b_056E[6];
    uint8_t * conditions_b_057A[1];
    int16_t conditions_b_057E[2];
    uint8_t * conditions_b_0582[1];
    int16_t conditions_b_0586[16];
    uint8_t * conditions_b_05A6[1];
    int16_t conditions_b_05AA[3];
    uint8_t * conditions_b_05B0[1];
    int16_t conditions_b_05B4[5];
    uint8_t * conditions_b_05BE[1];
    int16_t conditions_b_05C2[2];
    uint8_t * conditions_b_05C6[1];
    int16_t conditions_b_05CA[6];
    uint8_t * conditions_b_05D6[1];
    int16_t conditions_b_05DA[3];
    uint8_t * conditions_b_05E0[1];
    int16_t conditions_b_05E4[5];
    uint8_t * conditions_b_05EE[1];
    int16_t conditions_b_05F2[3];
    uint8_t * conditions_b_05F8[1];
    int16_t conditions_b_05FC[1];
    uint8_t * conditions_b_05FE[1];
    int16_t conditions_b_0602[2];
    uint8_t * conditions_b_0606[1];
    int16_t conditions_b_060A[3];
    uint8_t * conditions_b_0610[1];
    int16_t conditions_b_0614[1];
    uint8_t * conditions_b_0616[1];
    int16_t conditions_b_061A[3];
    uint8_t * conditions_b_0620[1];
    int16_t conditions_b_0624[3];
    uint8_t * conditions_b_062A[1];
    int16_t conditions_b_062E[1];
    uint8_t * conditions_b_0630[1];
    int16_t conditions_b_0634[2];
    uint8_t * conditions_b_0638[1];
    int16_t conditions_b_063C[2];
    uint8_t * conditions_b_0640[1];
    int16_t conditions_b_0644[2];
    uint8_t * conditions_b_0648[1];
    int16_t conditions_b_064C[2];
    uint8_t * conditions_b_0650[1];
    int16_t conditions_b_0654[10];
    uint8_t * conditions_b_0668[1];
    int16_t conditions_b_066C[4];
    uint8_t * conditions_b_0674[1];
    int16_t conditions_b_0678[10];
    uint8_t * conditions_b_068C[1];
    int16_t conditions_b_0690[24];
    uint8_t *sound_voices[37]; /* +A438: long[]: voice record of each sound */
    uint8_t unknown_C0A4CC[12884];
    int16_t display_candidate_inputs[8]; /* +D720: four source word pairs ($C0D752) */
    uint8_t unknown_C0D730[1056];
    ModelDataB model_data_b; /* $C0DB50: models in a code gap */
    uint8_t at_C0DDAE[8752]; /* $C0DDAE */
    /* +FFDE: C0FECE's table of mode keys (9, 7D, 3, 2, 1, 7F), each with the BRA to its arm; scanned from the last */
    struct GAME_PACKED { uint32_t key; uint16_t branch; int16_t displacement; } mode_branch[6];
    /* $C1000E */
    uint8_t unknown_C1000E[2];
    uint8_t unknown_C10000_0010[2];
    uint8_t * unknown_C10000_0012[1];
    uint32_t unknown_C10000_0016[1];
    uint8_t unknown_C10000_001A[2];
    uint8_t * unknown_C10000_001C[1];
    uint32_t unknown_C10000_0020[1];
    uint8_t unknown_C10000_0024[2];
    uint8_t * unknown_C10000_0026[1];
    uint32_t unknown_C10000_002A[1];
    uint8_t * unknown_C10000_002E[1];
    uint32_t unknown_C10000_0032[1];
    uint8_t unknown_C10000_0036[2];
    uint8_t * unknown_C10000_0038[1];
    uint32_t unknown_C10000_003C[2];
    uint8_t * unknown_C10000_0044[1];
    uint32_t unknown_C10000_0048[1];
    uint8_t * unknown_C10000_004C[1];
    uint8_t unknown_C10000_0050[2];
    uint8_t * unknown_C10000_0052[1];
    uint32_t unknown_C10000_0056[1];
    uint8_t * unknown_C10000_005A[1];
    uint32_t unknown_C10000_005E[1];
    uint8_t * unknown_C10000_0062[1];
    uint8_t unknown_C10000_0066[2];
    uint8_t * unknown_C10000_0068[1];
    uint8_t unknown_C10000_006C[2];
    uint8_t * unknown_C10000_006E[1];
    uint32_t unknown_C10000_0072[1];
    uint8_t * unknown_C10000_0076[1];
    uint32_t unknown_C10000_007A[1];
    uint8_t * unknown_C10000_007E[1];
    uint32_t unknown_C10000_0082[1];
    uint8_t * unknown_C10000_0086[1];
    uint8_t unknown_C10000_008A[2];
    uint8_t * unknown_C10000_008C[1];
    uint32_t unknown_C10000_0090[1];
    uint8_t unknown_C10000_0094[2];
    uint8_t * unknown_C10000_0096[1];
    uint32_t unknown_C10000_009A[1];
    uint8_t unknown_C10000_009E[2];
    uint8_t * unknown_C10000_00A0[1];
    uint32_t unknown_C10000_00A4[1];
    uint8_t unknown_C10000_00A8[2];
    uint8_t * unknown_C10000_00AA[1];
    uint32_t unknown_C10000_00AE[2];
    uint8_t * unknown_C10000_00B6[1];
    uint32_t unknown_C10000_00BA[1];
    uint8_t * unknown_C10000_00BE[1];
    uint32_t unknown_C10000_00C2[1];
    uint8_t * unknown_C10000_00C6[1];
    uint32_t unknown_C10000_00CA[1];
    uint8_t * unknown_C10000_00CE[1];
    uint32_t unknown_C10000_00D2[1];
    uint8_t * unknown_C10000_00D6[1];
    uint32_t unknown_C10000_00DA[1];
    uint8_t unknown_C10000_00DE[2];
    uint8_t * unknown_C10000_00E0[1];
    uint8_t unknown_C10000_00E4[2];
    uint8_t * unknown_C10000_00E6[1];
    uint8_t unknown_C10000_00EA[2];
    uint8_t * unknown_C10000_00EC[1];
    uint8_t unknown_C10000_00F0[2];
    uint8_t * unknown_C10000_00F2[1];
    uint32_t unknown_C10000_00F6[1];
    uint8_t unknown_C10000_00FA[2];
    uint8_t * unknown_C10000_00FC[1];
    uint32_t unknown_C10000_0100[1];
    uint8_t unknown_C10000_0104[2];
    uint8_t * unknown_C10000_0106[1];
    uint32_t unknown_C10000_010A[1];
    uint8_t * unknown_C10000_010E[1];
    uint8_t unknown_C10000_0112[2];
    uint8_t * unknown_C10000_0114[1];
    uint8_t unknown_C10000_0118[2];
    uint8_t * unknown_C10000_011A[1];
    uint8_t unknown_C10000_011E[2];
    uint8_t * unknown_C10000_0120[1];
    uint32_t unknown_C10000_0124[2];
    uint8_t * unknown_C10000_012C[1];
    uint8_t unknown_C10000_0130[2];
    uint8_t * unknown_C10000_0132[1];
    uint32_t unknown_C10000_0136[1];
    uint8_t * unknown_C10000_013A[1];
    uint8_t unknown_C10000_013E[2];
    uint8_t * unknown_C10000_0140[1];
    uint8_t unknown_C10000_0144[2];
    uint8_t * unknown_C10000_0146[1];
    uint32_t unknown_C10000_014A[1];
    uint8_t * unknown_C10000_014E[1];
    uint8_t unknown_C10000_0152[2];
    uint8_t * unknown_C10000_0154[1];
    uint32_t unknown_C10000_0158[1];
    uint8_t unknown_C10000_015C[2];
    uint8_t * unknown_C10000_015E[1];
    uint8_t unknown_C10000_0162[2];
    uint8_t * unknown_C10000_0164[1];
    uint32_t unknown_C10000_0168[2];
    uint8_t * unknown_C10000_0170[1];
    uint8_t unknown_C10000_0174[2];
    uint8_t * unknown_C10000_0176[1];
    uint32_t unknown_C10000_017A[2];
    uint8_t unknown_C10000_0182[2];
    uint8_t * unknown_C10000_0184[1];
    uint8_t unknown_C10000_0188[2];
    uint8_t * unknown_C10000_018A[1];
    uint32_t unknown_C10000_018E[2];
    uint8_t * unknown_C10000_0196[1];
    uint32_t unknown_C10000_019A[7];
    uint8_t * unknown_C10000_01B6[1];
    uint32_t unknown_C10000_01BA[14];
    uint8_t unknown_C10000_01F2[2];
    uint8_t * unknown_C10000_01F4[1];
    uint32_t unknown_C10000_01F8[1];
    uint8_t unknown_C10000_01FC[2];
    uint8_t * unknown_C10000_01FE[1];
    uint32_t unknown_C10000_0202[2];
    uint8_t * unknown_C10000_020A[1];
    uint32_t unknown_C10000_020E[1];
    uint8_t * unknown_C10000_0212[1];
    uint8_t unknown_C10000_0216[2];
    uint8_t * unknown_C10000_0218[1];
    uint32_t unknown_C10000_021C[1];
    uint8_t unknown_C10000_0220[2];
    uint8_t * unknown_C10000_0222[1];
    uint32_t unknown_C10000_0226[1];
    uint8_t * unknown_C10000_022A[1];
    uint8_t unknown_C10000_022E[2];
    uint8_t * unknown_C10000_0230[1];
    uint32_t unknown_C10000_0234[2];
    uint8_t * unknown_C10000_023C[1];
    uint32_t unknown_C10000_0240[1];
    uint8_t * unknown_C10000_0244[1];
    uint32_t unknown_C10000_0248[1];
    uint8_t * unknown_C10000_024C[1];
    uint32_t unknown_C10000_0250[1];
    uint8_t * unknown_C10000_0254[1];
    uint8_t unknown_C10000_0258[2];
    uint8_t * unknown_C10000_025A[1];
    uint32_t unknown_C10000_025E[1];
    uint8_t * unknown_C10000_0262[1];
    uint32_t unknown_C10000_0266[1];
    uint8_t unknown_C10000_026A[2];
    uint8_t * unknown_C10000_026C[1];
    uint32_t unknown_C10000_0270[1];
    uint8_t * unknown_C10000_0274[1];
    uint32_t unknown_C10000_0278[2];
    uint8_t * unknown_C10000_0280[1];
    uint32_t unknown_C10000_0284[1];
    uint8_t * unknown_C10000_0288[1];
    uint8_t unknown_C10000_028C[2];
    uint8_t * unknown_C10000_028E[1];
    uint32_t unknown_C10000_0292[1];
    uint8_t unknown_C10000_0296[2];
    uint8_t * unknown_C10000_0298[1];
    uint32_t unknown_C10000_029C[1];
    uint8_t * unknown_C10000_02A0[1];
    uint8_t unknown_C10000_02A4[2];
    uint8_t * unknown_C10000_02A6[1];
    uint32_t unknown_C10000_02AA[2];
    uint8_t * unknown_C10000_02B2[1];
    uint32_t unknown_C10000_02B6[1];
    uint8_t * unknown_C10000_02BA[1];
    uint8_t unknown_C10000_02BE[2];
    uint8_t * unknown_C10000_02C0[1];
    uint32_t unknown_C10000_02C4[1];
    uint8_t * unknown_C10000_02C8[1];
    uint32_t unknown_C10000_02CC[1];
    uint8_t unknown_C10000_02D0[2];
    uint8_t * unknown_C10000_02D2[1];
    uint32_t unknown_C10000_02D6[1];
    uint8_t unknown_C10000_02DA[2];
    uint8_t * unknown_C10000_02DC[1];
    uint32_t unknown_C10000_02E0[1];
    uint8_t * unknown_C10000_02E4[1];
    uint8_t unknown_C10000_02E8[2];
    uint8_t * unknown_C10000_02EA[1];
    uint32_t unknown_C10000_02EE[1];
    uint8_t * unknown_C10000_02F2[1];
    uint32_t unknown_C10000_02F6[1];
    uint8_t unknown_C10000_02FA[2];
    uint8_t * unknown_C10000_02FC[1];
    uint32_t unknown_C10000_0300[2];
    uint8_t * unknown_C10000_0308[1];
    uint32_t unknown_C10000_030C[1];
    uint8_t * unknown_C10000_0310[1];
    uint32_t unknown_C10000_0314[2];
    uint8_t * unknown_C10000_031C[1];
    uint32_t unknown_C10000_0320[1];
    uint8_t unknown_C10000_0324[2];
    uint8_t * unknown_C10000_0326[1];
    uint8_t unknown_C10000_032A[2];
    uint8_t * unknown_C10000_032C[1];
    uint32_t unknown_C10000_0330[8];
    uint8_t * unknown_C10000_0350[1];
    uint32_t unknown_C10000_0354[1];
    uint8_t unknown_C10000_0358[2];
    uint8_t * unknown_C10000_035A[1];
    uint32_t unknown_C10000_035E[1];
    uint8_t unknown_C10000_0362[2];
    uint8_t * unknown_C10000_0364[1];
    uint32_t unknown_C10000_0368[1];
    uint8_t unknown_C10000_036C[2];
    uint8_t * unknown_C10000_036E[1];
    uint32_t unknown_C10000_0372[1];
    uint8_t unknown_C10000_0376[2];
    uint8_t * unknown_C10000_0378[1];
    uint32_t unknown_C10000_037C[1];
    uint8_t * unknown_C10000_0380[1];
    uint32_t unknown_C10000_0384[2];
    uint8_t * unknown_C10000_038C[1];
    uint8_t unknown_C10000_0390[2];
    uint8_t * unknown_C10000_0392[1];
    uint8_t unknown_C10000_0396[2];
    uint8_t * unknown_C10000_0398[1];
    uint8_t unknown_C10000_039C[2];
    uint8_t * unknown_C10000_039E[1];
    uint32_t unknown_C10000_03A2[2];
    uint8_t unknown_C10000_03AA[2];
    uint8_t * unknown_C10000_03AC[1];
    uint32_t unknown_C10000_03B0[1];
    uint8_t unknown_C10000_03B4[2];
    uint8_t * unknown_C10000_03B6[1];
    uint32_t unknown_C10000_03BA[1];
    uint8_t unknown_C10000_03BE[2];
    uint8_t * unknown_C10000_03C0[1];
    uint8_t unknown_C10000_03C4[2];
    uint8_t * unknown_C10000_03C6[1];
    uint8_t unknown_C10000_03CA[2];
    uint8_t * unknown_C10000_03CC[1];
    uint32_t unknown_C10000_03D0[1];
    uint8_t * unknown_C10000_03D4[1];
    uint32_t unknown_C10000_03D8[1];
    uint8_t unknown_C10000_03DC[2];
    uint8_t * unknown_C10000_03DE[1];
    uint32_t unknown_C10000_03E2[1];
    uint8_t unknown_C10000_03E6[2];
    uint8_t * unknown_C10000_03E8[1];
    uint8_t unknown_C10000_03EC[2];
    uint8_t * unknown_C10000_03EE[1];
    uint32_t unknown_C10000_03F2[2];
    uint8_t * unknown_C10000_03FA[1];
    uint32_t unknown_C10000_03FE[1];
    uint8_t * unknown_C10000_0402[1];
    uint8_t unknown_C10000_0406[2];
    uint8_t * unknown_C10000_0408[1];
    uint32_t unknown_C10000_040C[1];
    uint8_t unknown_C10000_0410[2];
    uint8_t * unknown_C10000_0412[1];
    uint32_t unknown_C10000_0416[1];
    uint8_t * unknown_C10000_041A[1];
    uint8_t unknown_C10000_041E[2];
    uint8_t * unknown_C10000_0420[1];
    uint32_t unknown_C10000_0424[2];
    uint8_t * unknown_C10000_042C[1];
    uint32_t unknown_C10000_0430[1];
    uint8_t * unknown_C10000_0434[1];
    uint8_t unknown_C10000_0438[2];
    uint8_t * unknown_C10000_043A[1];
    uint8_t unknown_C10000_043E[2];
    uint8_t * unknown_C10000_0440[1];
    uint32_t unknown_C10000_0444[1];
    uint8_t * unknown_C10000_0448[1];
    uint32_t unknown_C10000_044C[1];
    uint8_t unknown_C10000_0450[2];
    uint8_t * unknown_C10000_0452[1];
    uint32_t unknown_C10000_0456[1];
    uint8_t * unknown_C10000_045A[1];
    uint8_t unknown_C10000_045E[2];
    uint8_t * unknown_C10000_0460[1];
    uint32_t unknown_C10000_0464[1];
    uint8_t * unknown_C10000_0468[1];
    uint8_t unknown_C10000_046C[2];
    uint8_t * unknown_C10000_046E[1];
    uint32_t unknown_C10000_0472[1];
    uint8_t unknown_C10000_0476[2];
    uint8_t * unknown_C10000_0478[1];
    uint32_t unknown_C10000_047C[1];
    uint8_t unknown_C10000_0480[2];
    uint8_t * unknown_C10000_0482[1];
    uint32_t unknown_C10000_0486[2];
    uint8_t * unknown_C10000_048E[1];
    uint32_t unknown_C10000_0492[1];
    uint8_t unknown_C10000_0496[2];
    uint8_t * unknown_C10000_0498[1];
    uint32_t unknown_C10000_049C[1];
    uint8_t * unknown_C10000_04A0[1];
    uint32_t unknown_C10000_04A4[1];
    uint8_t unknown_C10000_04A8[2];
    uint8_t * unknown_C10000_04AA[1];
    uint32_t unknown_C10000_04AE[1];
    uint8_t * unknown_C10000_04B2[1];
    uint32_t unknown_C10000_04B6[1];
    uint8_t unknown_C10000_04BA[2];
    uint8_t * unknown_C10000_04BC[1];
    uint32_t unknown_C10000_04C0[3];
    uint8_t unknown_C10000_04CC[2];
    uint8_t * unknown_C10000_04CE[1];
    uint8_t unknown_C10000_04D2[2];
    uint8_t * unknown_C10000_04D4[1];
    uint8_t unknown_C10000_04D8[2];
    uint8_t * unknown_C10000_04DA[1];
    uint32_t unknown_C10000_04DE[1];
    uint8_t * unknown_C10000_04E2[1];
    uint8_t unknown_C10000_04E6[2];
    uint8_t * unknown_C10000_04E8[1];
    uint32_t unknown_C10000_04EC[1];
    uint8_t unknown_C10000_04F0[2];
    uint8_t * unknown_C10000_04F2[1];
    uint32_t unknown_C10000_04F6[1];
    uint8_t unknown_C10000_04FA[2];
    uint8_t * unknown_C10000_04FC[1];
    uint32_t unknown_C10000_0500[2];
    uint8_t * unknown_C10000_0508[1];
    uint32_t unknown_C10000_050C[1];
    uint8_t unknown_C10000_0510[2];
    uint8_t * unknown_C10000_0512[1];
    uint32_t unknown_C10000_0516[1];
    uint8_t unknown_C10000_051A[2];
    uint8_t * unknown_C10000_051C[1];
    uint32_t unknown_C10000_0520[1];
    uint8_t unknown_C10000_0524[2];
    uint8_t * unknown_C10000_0526[1];
    uint8_t unknown_C10000_052A[2];
    uint8_t * unknown_C10000_052C[1];
    uint32_t unknown_C10000_0530[5];
    uint8_t unknown_C10000_0544[2];
    uint8_t * unknown_C10000_0546[1];
    uint32_t unknown_C10000_054A[2];
    uint8_t * unknown_C10000_0552[1];
    uint32_t unknown_C10000_0556[7];
    uint8_t * unknown_C10000_0572[1];
    uint32_t unknown_C10000_0576[5];
    uint8_t unknown_C10000_058A[2];
    uint8_t * unknown_C10000_058C[1];
    uint32_t unknown_C10000_0590[2];
    uint8_t unknown_C10000_0598[2];
    uint8_t * unknown_C10000_059A[1];
    uint32_t unknown_C10000_059E[2];
    uint8_t unknown_C10000_05A6[2];
    uint8_t * unknown_C10000_05A8[1];
    uint32_t unknown_C10000_05AC[1];
    uint8_t unknown_C10000_05B0[2];
    uint8_t * unknown_C10000_05B2[1];
    uint32_t unknown_C10000_05B6[1];
    uint8_t * unknown_C10000_05BA[1];
    uint8_t unknown_C10000_05BE[2];
    uint8_t * unknown_C10000_05C0[1];
    uint32_t unknown_C10000_05C4[1];
    uint8_t * unknown_C10000_05C8[1];
    uint32_t unknown_C10000_05CC[1];
    uint8_t * unknown_C10000_05D0[1];
    uint32_t unknown_C10000_05D4[2];
    uint8_t * unknown_C10000_05DC[1];
    uint32_t unknown_C10000_05E0[1];
    uint8_t * unknown_C10000_05E4[1];
    uint32_t unknown_C10000_05E8[1];
    uint8_t unknown_C10000_05EC[2];
    uint8_t * unknown_C10000_05EE[1];
    uint32_t unknown_C10000_05F2[1];
    uint8_t * unknown_C10000_05F6[1];
    uint32_t unknown_C10000_05FA[2];
    uint8_t * unknown_C10000_0602[1];
    uint8_t unknown_C10000_0606[2];
    uint8_t * unknown_C10000_0608[1];
    uint32_t unknown_C10000_060C[1];
    uint8_t * unknown_C10000_0610[1];
    uint8_t unknown_C10000_0614[2];
    uint8_t * unknown_C10000_0616[1];
    uint32_t unknown_C10000_061A[1];
    uint8_t unknown_C10000_061E[2];
    uint8_t * unknown_C10000_0620[1];
    uint32_t unknown_C10000_0624[1];
    uint8_t * unknown_C10000_0628[1];
    uint32_t unknown_C10000_062C[2];
    uint8_t * unknown_C10000_0634[1];
    uint32_t unknown_C10000_0638[1];
    uint8_t * unknown_C10000_063C[1];
    uint32_t unknown_C10000_0640[1];
    uint8_t unknown_C10000_0644[2];
    uint8_t * unknown_C10000_0646[1];
    uint32_t unknown_C10000_064A[1];
    uint8_t * unknown_C10000_064E[1];
    uint32_t unknown_C10000_0652[2];
    uint8_t * unknown_C10000_065A[1];
    uint8_t unknown_C10000_065E[2];
    uint8_t * unknown_C10000_0660[1];
    uint32_t unknown_C10000_0664[1];
    uint8_t * unknown_C10000_0668[1];
    uint32_t unknown_C10000_066C[1];
    uint8_t unknown_C10000_0670[2];
    uint8_t * unknown_C10000_0672[1];
    uint32_t unknown_C10000_0676[2];
    uint8_t * unknown_C10000_067E[1];
    uint32_t unknown_C10000_0682[2];
    uint8_t * unknown_C10000_068A[1];
    uint8_t unknown_C10000_068E[2];
    uint8_t * unknown_C10000_0690[1];
    uint32_t unknown_C10000_0694[1];
    uint8_t unknown_C10000_0698[2];
    uint8_t * unknown_C10000_069A[1];
    uint32_t unknown_C10000_069E[1];
    uint8_t * unknown_C10000_06A2[1];
    uint32_t unknown_C10000_06A6[1];
    uint8_t * unknown_C10000_06AA[1];
    uint32_t unknown_C10000_06AE[1];
    uint8_t unknown_C10000_06B2[2];
    uint8_t * unknown_C10000_06B4[1];
    uint32_t unknown_C10000_06B8[1];
    uint8_t * unknown_C10000_06BC[1];
    uint32_t unknown_C10000_06C0[1];
    uint8_t * unknown_C10000_06C4[1];
    uint32_t unknown_C10000_06C8[1];
    uint8_t * unknown_C10000_06CC[1];
    uint32_t unknown_C10000_06D0[13];
    uint8_t * unknown_C10000_0704[1];
    uint32_t unknown_C10000_0708[5];
    uint8_t * unknown_C10000_071C[1];
    uint32_t unknown_C10000_0720[1];
    uint8_t unknown_C10000_0724[2];
    uint8_t * unknown_C10000_0726[1];
    uint32_t unknown_C10000_072A[1];
    uint8_t unknown_C10000_072E[2];
    uint8_t * unknown_C10000_0730[1];
    uint32_t unknown_C10000_0734[2];
    uint8_t * unknown_C10000_073C[1];
    uint8_t unknown_C10000_0740[2];
    uint8_t * unknown_C10000_0742[1];
    uint32_t unknown_C10000_0746[1];
    uint8_t * unknown_C10000_074A[1];
    uint32_t unknown_C10000_074E[1];
    uint8_t unknown_C10000_0752[2];
    uint8_t * unknown_C10000_0754[1];
    uint32_t unknown_C10000_0758[1];
    uint8_t * unknown_C10000_075C[1];
    uint32_t unknown_C10000_0760[1];
    uint8_t * unknown_C10000_0764[1];
    uint32_t unknown_C10000_0768[1];
    uint8_t unknown_C10000_076C[2];
    uint8_t * unknown_C10000_076E[1];
    uint32_t unknown_C10000_0772[2];
    uint8_t * unknown_C10000_077A[1];
    uint32_t unknown_C10000_077E[1];
    uint8_t unknown_C10000_0782[2];
    uint8_t * unknown_C10000_0784[1];
    uint32_t unknown_C10000_0788[2];
    uint8_t * unknown_C10000_0790[1];
    uint32_t unknown_C10000_0794[2];
    uint8_t * unknown_C10000_079C[1];
    uint32_t unknown_C10000_07A0[1];
    uint8_t * unknown_C10000_07A4[1];
    uint32_t unknown_C10000_07A8[4];
    uint8_t * unknown_C10000_07B8[1];
    uint32_t unknown_C10000_07BC[4];
    uint8_t * unknown_C10000_07CC[1];
    uint32_t unknown_C10000_07D0[4];
    uint8_t unknown_C10000_07E0[2];
    uint8_t * unknown_C10000_07E2[1];
    uint32_t unknown_C10000_07E6[1];
    uint8_t unknown_C10000_07EA[2];
    uint8_t * unknown_C10000_07EC[1];
    uint32_t unknown_C10000_07F0[2];
    uint8_t * unknown_C10000_07F8[1];
    uint32_t unknown_C10000_07FC[2];
    uint8_t * unknown_C10000_0804[1];
    uint32_t unknown_C10000_0808[8];
    uint32_t menu_outcome_case_table[1282]; /* +828: four original long keys followed by branch instructions */
    uint8_t unknown_C11C30[2];
    uint16_t wheel_a; /* +1C32 */
    union GAME_PACKED {
        uint16_t wheel_b;
        struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

            uint8_t wheel_b_01;
            uint8_t unknown_C11C34[1];
#else

            uint8_t unknown_C11C34[1];
            uint8_t wheel_b_01;
#endif

        } s1C34;
    } u1C34; /* +1C34 */
    uint16_t wheel_c; /* +1C36 */
    uint16_t wheel_d; /* +1C38 */
    uint16_t wheel_length; /* +1C3A */
    uint8_t unknown_C11C3C[26064];
    uint32_t stage_callback; /* +820C: long: routine run by the next update */
    uint8_t *current_record; /* +8210: long: address of the current control record (memory map) */
    uint8_t *selected_control; /* +8214 */
    uint8_t unknown_C18218[4];
    union GAME_PACKED { uint32_t saved_view_l[5]; uint8_t saved_view[20]; }; /* +821C */
    uint8_t saved_view_0014[2];
    union GAME_PACKED { uint32_t saved_palette_l[34]; uint8_t saved_palette[136]; }; /* +8232 */
    uint32_t view_save_table[2]; /* +82BA */
    uint32_t palette_save_table[54]; /* +82C2 */
    uint8_t ciaa_port_copy; /* +839A: byte: last CIA-A port A; bit 6 = /FIR0 ($C1715C) */
    uint8_t unknown_C1839B[3841];
    union GAME_PACKED { uint32_t template_gates_x_l[512]; uint8_t template_gates_x[2048]; }; /* +929C */
    union GAME_PACKED { uint32_t template_gates_y_l[512]; uint8_t template_gates_y[2048]; }; /* +9A9C */
    union GAME_PACKED { uint32_t template_gates_z_l[512]; uint8_t template_gates_z[2048]; }; /* +A29C */
    uint16_t var_C1AA9C[54]; /* +AA9C */
    uint8_t *instrument_object; /* +AB08 */
    IlbmHeader instrument_header; /* $C1AB0C */
    uint8_t *instrument_planes[5]; /* +AB20 */
    uint8_t *panel_mask; /* +AB34 */
    uint8_t *frame_object; /* +AB38 */
    IlbmHeader frame_header; /* $C1AB3C */
    uint8_t *frame_planes[4]; /* +AB50 */
    uint8_t *panel_workspace; /* +AB60 */
    uint8_t *panel_subimages[4]; /* +AB64 */
    uint8_t *mode_table; /* +AB74: long: address of a table; bytes from +$12 */
    uint8_t mode_file_read_result[10]; /* +AB78 */
    int16_t expected_length; /* +AB82: word: its length less 2 */
    uint8_t menu_time_request[8]; /* +AB84 */
    uint8_t menu_time_request_08; /* +AB8C */
    union GAME_PACKED { uint32_t unknown_C1AB8D_l[4]; uint8_t unknown_C1AB8D[19]; };
    uint16_t menu_time_request_1c; /* +ABA0 */
    uint8_t unknown_C1ABA2[2];
    uint32_t menu_time_request_20; /* +ABA4 */
    uint32_t menu_time_request_24; /* +ABA8 */
    uint8_t *keyboard_input_descriptor; /* +ABAC */
    uint8_t unknown_C1ABB0[24];
    uint16_t raw_key_word; /* +ABC8 */
    uint8_t *external_input_descriptor; /* +ABCA */
    uint32_t external_input_release_handle; /* +ABCE */
    uint8_t unknown_C1ABD2[22];
    uint32_t gameport_buffer; /* +ABE8 */
    uint32_t external_input_handle; /* +ABEC */
    uint8_t unknown_C1ABF0[8];
    uint8_t at_C1ABF8[1]; /* +ABF8 */
    uint8_t at_C1ABF9[1]; /* +ABF9 */
    uint8_t at_C1ABFA[8]; /* +ABFA */
    uint8_t at_C1AC02[4]; /* +AC02 */
    uint16_t counter_x; /* +AC06 */
    uint16_t counter_y; /* +AC08 */
    uint8_t unknown_C1AC0A[3786];
    int8_t view_span_offsets[7312]; /* $C1BAD4 */
    uint8_t control_deltas[42]; /* $C1D764 */
    uint16_t origin_pairs_a[42]; /* $C1D78E */
    int16_t grid_adjust_words[32]; /* $C1D7E2 */
    uint16_t origin_pairs_b[42]; /* $C1D822 */
    uint16_t translation_pairs_b[32]; /* $C1D876 */
    uint8_t template_pairs[32]; /* $C1D8B6 */
    uint8_t grid_adjust_bytes[258]; /* +D8D6: 129 signed byte pairs, $C1D8D6-$C1D9D7 ($C093E0) */
    uint16_t magnitude_table[695]; /* +D9D8: word[]: sqrt(1 + (i/256)^2), 2.14 */
    int8_t shift_table[472]; /* +DF46 */
    int16_t cache_thresholds[8]; /* +E11E */    uint8_t unknown_C1E12E[7890];
    /* $C20000 */
    union GAME_PACKED { int16_t unknown_C20000_w[2]; uint8_t unknown_C20000[4]; };
    uint8_t * unknown_C20000_0004[1];
    int16_t unknown_C20000_0008[1];
    uint8_t * unknown_C20000_000A[1];
    int16_t unknown_C20000_000E[40];
    uint8_t * unknown_C20000_005E[1];
    int16_t unknown_C20000_0062[3];
    uint8_t * unknown_C20000_0068[1];
    int16_t unknown_C20000_006C[31];
    uint8_t * unknown_C20000_00AA[1];
    int16_t unknown_C20000_00AE[6];
    uint8_t * unknown_C20000_00BA[1];
    int16_t unknown_C20000_00BE[16];
    uint8_t * unknown_C20000_00DE[1];
    int16_t unknown_C20000_00E2[3];
    uint8_t * unknown_C20000_00E8[1];
    int16_t unknown_C20000_00EC[15];
    uint8_t * unknown_C20000_010A[1];
    int16_t unknown_C20000_010E[6];
    uint8_t * unknown_C20000_011A[1];
    int16_t unknown_C20000_011E[1];
    uint8_t * unknown_C20000_0120[1];
    int16_t unknown_C20000_0124[34];
    uint8_t * unknown_C20000_0168[1];
    int16_t unknown_C20000_016C[4];
    uint8_t * unknown_C20000_0174[1];
    int16_t unknown_C20000_0178[9];
    uint8_t * unknown_C20000_018A[1];
    int16_t unknown_C20000_018E[2];
    uint8_t * unknown_C20000_0192[1];
    int16_t unknown_C20000_0196[9];
    uint8_t * unknown_C20000_01A8[1];
    int16_t unknown_C20000_01AC[1];
    uint8_t * unknown_C20000_01AE[1];
    int16_t unknown_C20000_01B2[1];
    uint8_t * unknown_C20000_01B4[1];
    int16_t unknown_C20000_01B8[21];
    uint8_t * unknown_C20000_01E2[1];
    int16_t unknown_C20000_01E6[12];
    uint8_t * unknown_C20000_01FE[1];
    int16_t unknown_C20000_0202[3];
    uint8_t * unknown_C20000_0208[1];
    int16_t unknown_C20000_020C[2];
    uint8_t * unknown_C20000_0210[1];
    int16_t unknown_C20000_0214[1];
    uint8_t * unknown_C20000_0216[1];
    int16_t unknown_C20000_021A[2];
    uint8_t * unknown_C20000_021E[1];
    int16_t unknown_C20000_0222[21];
    uint8_t * unknown_C20000_024C[1];
    int16_t unknown_C20000_0250[18];
    uint8_t * unknown_C20000_0274[1];
    int16_t unknown_C20000_0278[35];
    uint8_t * unknown_C20000_02BE[1];
    int16_t unknown_C20000_02C2[1];
    uint8_t * unknown_C20000_02C4[1];
    int16_t unknown_C20000_02C8[15];
    uint8_t * unknown_C20000_02E6[1];
    int16_t unknown_C20000_02EA[1];
    uint8_t * unknown_C20000_02EC[1];
    int16_t unknown_C20000_02F0[48];
    uint8_t * unknown_C20000_0350[1];
    int16_t unknown_C20000_0354[19];
    uint8_t * unknown_C20000_037A[1];
    int16_t unknown_C20000_037E[33];
    uint8_t * unknown_C20000_03C0[1];
    int16_t unknown_C20000_03C4[12];
    uint8_t * unknown_C20000_03DC[1];
    int16_t unknown_C20000_03E0[16];
    uint8_t * unknown_C20000_0400[1];
    int16_t unknown_C20000_0404[4];
    uint8_t * unknown_C20000_040C[1];
    int16_t unknown_C20000_0410[1];
    uint8_t * unknown_C20000_0412[1];
    int16_t unknown_C20000_0416[3];
    uint8_t * unknown_C20000_041C[1];
    int16_t unknown_C20000_0420[1];
    uint8_t * unknown_C20000_0422[1];
    int16_t unknown_C20000_0426[1];
    uint8_t * unknown_C20000_0428[1];
    int16_t unknown_C20000_042C[11];
    uint8_t * unknown_C20000_0442[1];
    int16_t unknown_C20000_0446[12];
    uint8_t * unknown_C20000_045E[1];
    int16_t unknown_C20000_0462[25];
    uint8_t * unknown_C20000_0494[1];
    int16_t unknown_C20000_0498[4];
    uint8_t * unknown_C20000_04A0[1];
    int16_t unknown_C20000_04A4[1];
    uint8_t * unknown_C20000_04A6[1];
    int16_t unknown_C20000_04AA[3];
    uint8_t * unknown_C20000_04B0[1];
    int16_t unknown_C20000_04B4[1];
    uint8_t * unknown_C20000_04B6[1];
    int16_t unknown_C20000_04BA[56];
    uint8_t * unknown_C20000_052A[1];
    int16_t unknown_C20000_052E[4];
    uint8_t * unknown_C20000_0536[1];
    int16_t unknown_C20000_053A[1];
    uint8_t * unknown_C20000_053C[1];
    int16_t unknown_C20000_0540[2];
    uint8_t * unknown_C20000_0544[1];
    int16_t unknown_C20000_0548[1];
    uint8_t * unknown_C20000_054A[1];
    int16_t unknown_C20000_054E[23];
    uint8_t * unknown_C20000_057C[1];
    int16_t unknown_C20000_0580[11];
    uint8_t * unknown_C20000_0596[1];
    int16_t unknown_C20000_059A[14];
    uint8_t * unknown_C20000_05B6[1];
    int16_t unknown_C20000_05BA[4];
    uint8_t * unknown_C20000_05C2[1];
    int16_t unknown_C20000_05C6[1];
    uint8_t * unknown_C20000_05C8[1];
    int16_t unknown_C20000_05CC[3];
    uint8_t * unknown_C20000_05D2[1];
    int16_t unknown_C20000_05D6[1];
    uint8_t * unknown_C20000_05D8[1];
    int16_t unknown_C20000_05DC[1];
    uint8_t * unknown_C20000_05DE[1];
    int16_t unknown_C20000_05E2[48];
    uint8_t * unknown_C20000_0642[1];
    int16_t unknown_C20000_0646[3];
    uint8_t * unknown_C20000_064C[1];
    int16_t unknown_C20000_0650[6];
    uint8_t * unknown_C20000_065C[1];
    int16_t unknown_C20000_0660[1];
    uint8_t * unknown_C20000_0662[1];
    int16_t unknown_C20000_0666[20];
    uint8_t * unknown_C20000_068E[1];
    int16_t unknown_C20000_0692[4];
    uint8_t * unknown_C20000_069A[1];
    int16_t unknown_C20000_069E[3];
    uint8_t * unknown_C20000_06A4[1];
    int16_t unknown_C20000_06A8[5];
    uint8_t * unknown_C20000_06B2[1];
    int16_t unknown_C20000_06B6[15];
    uint8_t * unknown_C20000_06D4[1];
    int16_t unknown_C20000_06D8[9];
    uint8_t * unknown_C20000_06EA[1];
    int16_t unknown_C20000_06EE[1];
    uint8_t * unknown_C20000_06F0[1];
    int16_t unknown_C20000_06F4[85];
    uint8_t * unknown_C20000_079E[1];
    int16_t unknown_C20000_07A2[3];
    uint8_t * unknown_C20000_07A8[1];
    int16_t unknown_C20000_07AC[24];
    uint8_t * unknown_C20000_07DC[1];
    int16_t unknown_C20000_07E0[2];
    uint8_t * unknown_C20000_07E4[1];
    int16_t unknown_C20000_07E8[12];
    uint8_t * unknown_C20000_0800[1];
    int16_t unknown_C20000_0804[2];
    uint8_t * unknown_C20000_0808[1];
    int16_t unknown_C20000_080C[1];
    uint8_t * unknown_C20000_080E[1];
    int16_t unknown_C20000_0812[13];
    uint8_t * unknown_C20000_082C[1];
    int16_t unknown_C20000_0830[6];
    uint8_t * unknown_C20000_083C[1];
    int16_t unknown_C20000_0840[2];
    uint8_t * unknown_C20000_0844[1];
    int16_t unknown_C20000_0848[11];
    uint8_t * unknown_C20000_085E[1];
    int16_t unknown_C20000_0862[5];
    uint8_t * unknown_C20000_086C[1];
    int16_t unknown_C20000_0870[4];
    uint8_t * unknown_C20000_0878[1];
    int16_t unknown_C20000_087C[3];
    uint8_t * unknown_C20000_0882[1];
    int16_t unknown_C20000_0886[11];
    uint8_t * unknown_C20000_089C[1];
    int16_t unknown_C20000_08A0[3];
    uint8_t * unknown_C20000_08A6[1];
    int16_t unknown_C20000_08AA[2];
    uint8_t * unknown_C20000_08AE[1];
    int16_t unknown_C20000_08B2[17];
    union GAME_PACKED { int16_t alignment_near_w[12]; uint8_t alignment_near[24]; }; /* +8D4 */
    union GAME_PACKED { int16_t alignment_far_w[20]; uint8_t alignment_far[40]; }; /* +8EC */
    uint8_t * alignment_far_0028[1];
    int16_t alignment_far_002C[1];
    uint8_t * alignment_far_002E[1];
    int16_t alignment_far_0032[3];
    uint8_t * alignment_far_0038[1];
    int16_t alignment_far_003C[77];
    uint8_t * alignment_far_00D6[1];
    int16_t alignment_far_00DA[2];
    uint8_t * alignment_far_00DE[1];
    int16_t alignment_far_00E2[42];
    uint8_t * alignment_far_0136[1];
    int16_t alignment_far_013A[1];
    uint8_t * alignment_far_013C[1];
    int16_t alignment_far_0140[13];
    uint8_t * alignment_far_015A[1];
    int16_t alignment_far_015E[1];
    uint8_t * alignment_far_0160[1];
    int16_t alignment_far_0164[3];
    uint8_t * alignment_far_016A[1];
    int16_t alignment_far_016E[9];
    uint8_t * alignment_far_0180[1];
    int16_t alignment_far_0184[1];
    uint8_t * alignment_far_0186[1];
    int16_t alignment_far_018A[58];
    uint8_t * alignment_far_01FE[1];
    int16_t alignment_far_0202[20];
    uint8_t * alignment_far_022A[1];
    int16_t alignment_far_022E[46];
    uint8_t * alignment_far_028A[1];
    int16_t alignment_far_028E[25];
    uint8_t * alignment_far_02C0[1];
    int16_t alignment_far_02C4[46];
    uint8_t * alignment_far_0320[1];
    int16_t alignment_far_0324[14];
    uint8_t * alignment_far_0340[1];
    int16_t alignment_far_0344[1];
    uint8_t * alignment_far_0346[1];
    int16_t alignment_far_034A[5];
    uint8_t * alignment_far_0354[1];
    int16_t alignment_far_0358[9];
    uint8_t * alignment_far_036A[1];
    int16_t alignment_far_036E[1];
    uint8_t * alignment_far_0370[1];
    int16_t alignment_far_0374[33];
    uint8_t * alignment_far_03B6[1];
    int16_t alignment_far_03BA[24];
    uint8_t * alignment_far_03EA[1];
    int16_t alignment_far_03EE[52];
    uint8_t * alignment_far_0456[1];
    int16_t alignment_far_045A[27];
    uint8_t * alignment_far_0490[1];
    int16_t alignment_far_0494[1];
    uint8_t * alignment_far_0496[1];
    int16_t alignment_far_049A[1];
    uint8_t * alignment_far_049C[1];
    int16_t alignment_far_04A0[53];
    uint8_t * alignment_far_050A[1];
    int16_t alignment_far_050E[13];
    uint8_t * alignment_far_0528[1];
    int16_t alignment_far_052C[3];
    uint8_t * alignment_far_0532[1];
    int16_t alignment_far_0536[30];
    uint8_t * alignment_far_0572[1];
    int16_t alignment_far_0576[1];
    uint8_t * alignment_far_0578[1];
    int16_t alignment_far_057C[1];
    uint8_t * alignment_far_057E[1];
    int16_t alignment_far_0582[4];
    uint8_t * alignment_far_058A[1];
    int16_t alignment_far_058E[28];
    uint8_t * alignment_far_05C6[1];
    int16_t alignment_far_05CA[8];
    uint8_t * alignment_far_05DA[1];
    int16_t alignment_far_05DE[36];
    uint8_t * alignment_far_0626[1];
    int16_t alignment_far_062A[50];
    uint8_t * alignment_far_068E[1];
    int16_t alignment_far_0692[36];
    uint8_t * alignment_far_06DA[1];
    int16_t alignment_far_06DE[79];
    uint8_t * alignment_far_077C[1];
    int16_t alignment_far_0780[8];
    uint8_t * alignment_far_0790[1];
    int16_t alignment_far_0794[5];
    uint8_t * alignment_far_079E[1];
    int16_t alignment_far_07A2[5];
    uint8_t * alignment_far_07AC[1];
    int16_t alignment_far_07B0[1];
    uint8_t * alignment_far_07B2[1];
    int16_t alignment_far_07B6[23];
    uint8_t * alignment_far_07E4[1];
    int16_t alignment_far_07E8[18];
    uint8_t * alignment_far_080C[1];
    int16_t alignment_far_0810[1];
    uint8_t * alignment_far_0812[1];
    int16_t alignment_far_0816[50];
    uint8_t * alignment_far_087A[1];
    int16_t alignment_far_087E[6];
    uint8_t * alignment_far_088A[1];
    int16_t alignment_far_088E[36];
    uint8_t * alignment_far_08D6[1];
    int16_t alignment_far_08DA[16];
    uint8_t * alignment_far_08FA[1];
    int16_t alignment_far_08FE[4];
    uint8_t * alignment_far_0906[1];
    int16_t alignment_far_090A[9];
    uint8_t * alignment_far_091C[1];
    int16_t alignment_far_0920[2];
    uint8_t * alignment_far_0924[1];
    int16_t alignment_far_0928[16];
    uint8_t * alignment_far_0948[1];
    int16_t alignment_far_094C[5];
    uint8_t * alignment_far_0956[1];
    int16_t alignment_far_095A[22];
    uint8_t * alignment_far_0986[1];
    int16_t alignment_far_098A[4];
    uint8_t * alignment_far_0992[1];
    int16_t alignment_far_0996[16];
    uint8_t * alignment_far_09B6[1];
    int16_t alignment_far_09BA[10];
    uint8_t * alignment_far_09CE[1];
    int16_t alignment_far_09D2[1];
    uint8_t * alignment_far_09D4[1];
    int16_t alignment_far_09D8[15];
    uint8_t * alignment_far_09F6[1];
    int16_t alignment_far_09FA[1];
    uint8_t * alignment_far_09FC[1];
    int16_t alignment_far_0A00[13];
    uint8_t * alignment_far_0A1A[1];
    int16_t alignment_far_0A1E[12];
    uint8_t * alignment_far_0A36[1];
    int16_t alignment_far_0A3A[14];
    uint8_t * alignment_far_0A56[1];
    int16_t alignment_far_0A5A[7];
    uint8_t * alignment_far_0A68[1];
    int16_t alignment_far_0A6C[23];
    uint8_t * alignment_far_0A9A[1];
    int16_t alignment_far_0A9E[11];
    uint8_t * alignment_far_0AB4[1];
    int16_t alignment_far_0AB8[3];
    uint8_t * alignment_far_0ABE[1];
    int16_t alignment_far_0AC2[1];
    uint8_t * alignment_far_0AC4[1];
    int16_t alignment_far_0AC8[40];
    uint8_t * alignment_far_0B18[1];
    int16_t alignment_far_0B1C[6];
    uint8_t * alignment_far_0B28[1];
    int16_t alignment_far_0B2C[2];
    uint8_t * alignment_far_0B30[1];
    int16_t alignment_far_0B34[1];
    uint8_t * alignment_far_0B36[1];
    int16_t alignment_far_0B3A[46];
    uint8_t * alignment_far_0B96[1];
    int16_t alignment_far_0B9A[6];
    uint8_t * alignment_far_0BA6[1];
    int16_t alignment_far_0BAA[1];
    uint8_t * alignment_far_0BAC[1];
    int16_t alignment_far_0BB0[4];
    uint8_t * alignment_far_0BB8[1];
    int16_t alignment_far_0BBC[2];
    uint8_t * alignment_far_0BC0[1];
    int16_t alignment_far_0BC4[33];
    uint8_t * alignment_far_0C06[1];
    int16_t alignment_far_0C0A[6];
    uint8_t * alignment_far_0C16[1];
    int16_t alignment_far_0C1A[1];
    uint8_t * alignment_far_0C1C[1];
    int16_t alignment_far_0C20[4];
    uint8_t * alignment_far_0C28[1];
    int16_t alignment_far_0C2C[4];
    uint8_t * alignment_far_0C34[1];
    int16_t alignment_far_0C38[52];
    uint8_t * alignment_far_0CA0[1];
    int16_t alignment_far_0CA4[8];
    uint8_t * alignment_far_0CB4[1];
    int16_t alignment_far_0CB8[1];
    uint8_t * alignment_far_0CBA[1];
    int16_t alignment_far_0CBE[3];
    uint8_t * alignment_far_0CC4[1];
    int16_t alignment_far_0CC8[1];
    uint8_t * alignment_far_0CCA[1];
    int16_t alignment_far_0CCE[22];
    uint8_t * alignment_far_0CFA[1];
    int16_t alignment_far_0CFE[1];
    uint8_t * alignment_far_0D00[1];
    int16_t alignment_far_0D04[1];
    uint8_t * alignment_far_0D06[1];
    int16_t alignment_far_0D0A[3];
    uint8_t * alignment_far_0D10[1];
    int16_t alignment_far_0D14[1];
    uint8_t * alignment_far_0D16[1];
    int16_t alignment_far_0D1A[31];
    uint8_t * alignment_far_0D58[1];
    int16_t alignment_far_0D5C[24];
    uint8_t * alignment_far_0D8C[1];
    int16_t alignment_far_0D90[8];
    uint8_t * alignment_far_0DA0[1];
    int16_t alignment_far_0DA4[1];
    uint8_t * alignment_far_0DA6[1];
    int16_t alignment_far_0DAA[3];
    uint8_t * alignment_far_0DB0[1];
    int16_t alignment_far_0DB4[10];
    uint8_t * alignment_far_0DC8[1];
    int16_t alignment_far_0DCC[22];
    uint8_t * alignment_far_0DF8[1];
    int16_t alignment_far_0DFC[1];
    uint8_t * alignment_far_0DFE[1];
    int16_t alignment_far_0E02[1];
    uint8_t * alignment_far_0E04[1];
    int16_t alignment_far_0E08[3];
    uint8_t * alignment_far_0E0E[1];
    int16_t alignment_far_0E12[1];
    uint8_t * alignment_far_0E14[1];
    int16_t alignment_far_0E18[62];
    uint8_t * alignment_far_0E94[1];
    int16_t alignment_far_0E98[42];
    uint8_t * alignment_far_0EEC[1];
    int16_t alignment_far_0EF0[8];
    uint8_t * alignment_far_0F00[1];
    int16_t alignment_far_0F04[109];
    uint8_t * alignment_far_0FDE[1];
    int16_t alignment_far_0FE2[1];
    uint8_t * alignment_far_0FE4[1];
    int16_t alignment_far_0FE8[34];
    uint8_t * alignment_far_102C[1];
    int16_t alignment_far_1030[1];
    uint8_t * alignment_far_1032[1];
    int16_t alignment_far_1036[17];
    uint8_t * alignment_far_1058[1];
    int16_t alignment_far_105C[1];
    uint8_t * alignment_far_105E[1];
    int16_t alignment_far_1062[13];
    uint8_t * alignment_far_107C[1];
    int16_t alignment_far_1080[1];
    uint8_t * alignment_far_1082[1];
    int16_t alignment_far_1086[1];
    uint8_t * alignment_far_1088[1];
    int16_t alignment_far_108C[11];
    uint8_t * alignment_far_10A2[1];
    int16_t alignment_far_10A6[1];
    uint8_t * alignment_far_10A8[1];
    int16_t alignment_far_10AC[12];
    uint8_t * alignment_far_10C4[1];
    int16_t alignment_far_10C8[36];
    uint8_t * alignment_far_1110[1];
    int16_t alignment_far_1114[1];
    uint8_t * alignment_far_1116[1];
    int16_t alignment_far_111A[14];
    uint8_t * alignment_far_1136[1];
    int16_t alignment_far_113A[138];
    uint8_t * alignment_far_124E[1];
    int16_t alignment_far_1252[1];
    uint8_t * alignment_far_1254[1];
    int16_t alignment_far_1258[6];
    uint8_t * alignment_far_1264[1];
    int16_t alignment_far_1268[110];
    uint8_t * alignment_far_1344[1];
    int16_t alignment_far_1348[1];
    uint8_t * alignment_far_134A[1];
    int16_t alignment_far_134E[6];
    uint8_t * alignment_far_135A[1];
    int16_t alignment_far_135E[31];
    uint8_t * alignment_far_139C[1];
    int16_t alignment_far_13A0[1];
    uint8_t * alignment_far_13A2[1];
    int16_t alignment_far_13A6[6];
    uint8_t * alignment_far_13B2[1];
    int16_t alignment_far_13B6[180];
    uint8_t * alignment_far_151E[1];
    int16_t alignment_far_1522[118];
    uint8_t * alignment_far_160E[1];
    int16_t alignment_far_1612[84];
    uint8_t * alignment_far_16BA[1];
    int16_t alignment_far_16BE[1];
    uint8_t * alignment_far_16C0[1];
    int16_t alignment_far_16C4[6];
    uint8_t * alignment_far_16D0[1];
    int16_t alignment_far_16D4[68];
    ModelDescriptor model_descriptors[219]; /* $C22048: 20-byte descriptors; 0-15 the scene table, 16 the current scene, 20 a scratch copy */
    uint8_t unknown_C23164[16];
    int16_t var_C23174[599]; /* $C23174 */
    union GAME_PACKED { int16_t at_C23622_w[36]; uint8_t at_C23622[72]; }; /* $C23622 */
    union GAME_PACKED { int16_t at_C2366A_w[34]; uint8_t at_C2366A[68]; }; /* $C2366A */
    uint8_t * at_C2366A_0044[1];
    int16_t at_C2366A_0048[1];
    uint8_t * at_C2366A_004A[1];
    int16_t at_C2366A_004E[1];
    uint8_t * at_C2366A_0050[1];
    int16_t at_C2366A_0054[2];
    uint8_t * at_C2366A_0058[1];
    int16_t at_C2366A_005C[1];
    uint8_t * at_C2366A_005E[1];
    int16_t at_C2366A_0062[23];
    uint8_t * at_C2366A_0090[1];
    int16_t at_C2366A_0094[4];
    uint8_t * at_C2366A_009C[1];
    int16_t at_C2366A_00A0[8];
    uint8_t * at_C2366A_00B0[1];
    int16_t at_C2366A_00B4[1];
    uint8_t * at_C2366A_00B6[1];
    int16_t at_C2366A_00BA[21];
    uint8_t * at_C2366A_00E4[1];
    int16_t at_C2366A_00E8[2];
    uint8_t * at_C2366A_00EC[1];
    int16_t at_C2366A_00F0[1];
    uint8_t * at_C2366A_00F2[1];
    int16_t at_C2366A_00F6[7];
    uint8_t * at_C2366A_0104[1];
    int16_t at_C2366A_0108[3];
    uint8_t * at_C2366A_010E[1];
    int16_t at_C2366A_0112[2];
    uint8_t * at_C2366A_0116[1];
    int16_t at_C2366A_011A[3];
    uint8_t * at_C2366A_0120[1];
    int16_t at_C2366A_0124[3];
    uint8_t * at_C2366A_012A[1];
    int16_t at_C2366A_012E[7];
    uint8_t * at_C2366A_013C[1];
    int16_t at_C2366A_0140[3];
    uint8_t * at_C2366A_0146[1];
    int16_t at_C2366A_014A[20];
    uint8_t * at_C2366A_0172[1];
    int16_t at_C2366A_0176[1];
    uint8_t * at_C2366A_0178[1];
    int16_t at_C2366A_017C[3];
    uint8_t * at_C2366A_0182[1];
    int16_t at_C2366A_0186[2];
    uint8_t * at_C2366A_018A[1];
    int16_t at_C2366A_018E[9];
    uint8_t * at_C2366A_01A0[1];
    int16_t at_C2366A_01A4[13];
    uint8_t * at_C2366A_01BE[1];
    int16_t at_C2366A_01C2[5];
    uint8_t * at_C2366A_01CC[1];
    int16_t at_C2366A_01D0[7];
    uint8_t * at_C2366A_01DE[1];
    int16_t at_C2366A_01E2[5];
    uint8_t * at_C2366A_01EC[1];
    int16_t at_C2366A_01F0[1];
    uint8_t * at_C2366A_01F2[1];
    int16_t at_C2366A_01F6[2];
    uint8_t * at_C2366A_01FA[1];
    int16_t at_C2366A_01FE[1];
    uint8_t * at_C2366A_0200[1];
    int16_t at_C2366A_0204[60];
    uint8_t * at_C2366A_027C[1];
    int16_t at_C2366A_0280[2];
    uint8_t * at_C2366A_0284[1];
    int16_t at_C2366A_0288[5];
    uint8_t * at_C2366A_0292[1];
    int16_t at_C2366A_0296[2];
    uint8_t * at_C2366A_029A[1];
    int16_t at_C2366A_029E[2];
    uint8_t * at_C2366A_02A2[1];
    int16_t at_C2366A_02A6[93];
    uint8_t * at_C2366A_0360[1];
    int16_t at_C2366A_0364[29];
    uint8_t * at_C2366A_039E[1];
    int16_t at_C2366A_03A2[13];
    union GAME_PACKED { int16_t at_C23A26_w[6]; uint8_t at_C23A26[12]; }; /* $C23A26 */
    union GAME_PACKED { int16_t at_C23A32_w[18]; uint8_t at_C23A32[36]; }; /* $C23A32 */
    union GAME_PACKED { int16_t at_C23A56_w[21]; uint8_t at_C23A56[42]; }; /* $C23A56 */
    uint8_t * at_C23A56_002A[1];
    int16_t at_C23A56_002E[23];
    uint8_t * at_C23A56_005C[1];
    int16_t at_C23A56_0060[103];
    uint8_t * at_C23A56_012E[1];
    int16_t at_C23A56_0132[18];
    uint8_t * at_C23A56_0156[1];
    int16_t at_C23A56_015A[124];
    uint8_t * at_C23A56_0252[1];
    int16_t at_C23A56_0256[20];
    uint8_t * at_C23A56_027E[1];
    int16_t at_C23A56_0282[17];
    uint8_t * at_C23A56_02A4[1];
    int16_t at_C23A56_02A8[1];
    uint8_t * at_C23A56_02AA[1];
    int16_t at_C23A56_02AE[40];
    uint8_t * at_C23A56_02FE[1];
    int16_t at_C23A56_0302[22];
    uint8_t * at_C23A56_032E[1];
    int16_t at_C23A56_0332[1];
    uint8_t * at_C23A56_0334[1];
    int16_t at_C23A56_0338[34];
    uint8_t * at_C23A56_037C[1];
    int16_t at_C23A56_0380[7];
    uint8_t * at_C23A56_038E[1];
    int16_t at_C23A56_0392[2];
    uint8_t * at_C23A56_0396[1];
    int16_t at_C23A56_039A[35];
    uint8_t * at_C23A56_03E0[1];
    int16_t at_C23A56_03E4[12];
    uint8_t * at_C23A56_03FC[1];
    int16_t at_C23A56_0400[15];
    uint8_t * at_C23A56_041E[1];
    int16_t at_C23A56_0422[2];
    uint8_t * at_C23A56_0426[1];
    int16_t at_C23A56_042A[1];
    uint8_t * at_C23A56_042C[1];
    int16_t at_C23A56_0430[2];
    uint8_t * at_C23A56_0434[1];
    int16_t at_C23A56_0438[1];
    uint8_t * at_C23A56_043A[1];
    int16_t at_C23A56_043E[1];
    uint8_t * at_C23A56_0440[1];
    int16_t at_C23A56_0444[83];
    uint8_t * at_C23A56_04EA[1];
    int16_t at_C23A56_04EE[8];
    uint8_t * at_C23A56_04FE[1];
    int16_t at_C23A56_0502[1];
    uint8_t * at_C23A56_0504[1];
    int16_t at_C23A56_0508[85];
    uint8_t * at_C23A56_05B2[1];
    int16_t at_C23A56_05B6[5];
    uint8_t * at_C23A56_05C0[1];
    int16_t at_C23A56_05C4[3];
    uint8_t * at_C23A56_05CA[1];
    int16_t at_C23A56_05CE[41];
    uint8_t * at_C23A56_0620[1];
    int16_t at_C23A56_0624[11];
    uint8_t * at_C23A56_063A[1];
    int16_t at_C23A56_063E[2];
    uint8_t * at_C23A56_0642[1];
    int16_t at_C23A56_0646[3];
    uint8_t * at_C23A56_064C[1];
    int16_t at_C23A56_0650[66];
    uint8_t * at_C23A56_06D4[1];
    int16_t at_C23A56_06D8[22];
    uint8_t * at_C23A56_0704[1];
    int16_t at_C23A56_0708[1];
    uint8_t * at_C23A56_070A[1];
    int16_t at_C23A56_070E[12];
    uint8_t * at_C23A56_0726[1];
    int16_t at_C23A56_072A[41];
    uint8_t * at_C23A56_077C[1];
    int16_t at_C23A56_0780[3];
    uint8_t * at_C23A56_0786[1];
    int16_t at_C23A56_078A[8];
    uint8_t * at_C23A56_079A[1];
    int16_t at_C23A56_079E[1];
    uint8_t * at_C23A56_07A0[1];
    int16_t at_C23A56_07A4[59];
    uint8_t * at_C23A56_081A[1];
    int16_t at_C23A56_081E[2];
    uint8_t * at_C23A56_0822[1];
    int16_t at_C23A56_0826[2];
    uint8_t * at_C23A56_082A[1];
    int16_t at_C23A56_082E[2];
    uint8_t * at_C23A56_0832[1];
    int16_t at_C23A56_0836[3];
    uint8_t * at_C23A56_083C[1];
    int16_t at_C23A56_0840[24];
    uint8_t * at_C23A56_0870[1];
    int16_t at_C23A56_0874[1];
    uint8_t * at_C23A56_0876[1];
    int16_t at_C23A56_087A[3];
    uint8_t * at_C23A56_0880[1];
    int16_t at_C23A56_0884[7];
    uint8_t * at_C23A56_0892[1];
    int16_t at_C23A56_0896[7];
    uint8_t * at_C23A56_08A4[1];
    int16_t at_C23A56_08A8[8];
    uint8_t * at_C23A56_08B8[1];
    int16_t at_C23A56_08BC[10];
    uint8_t * at_C23A56_08D0[1];
    int16_t at_C23A56_08D4[1];
    uint8_t * at_C23A56_08D6[1];
    int16_t at_C23A56_08DA[4];
    uint8_t * at_C23A56_08E2[1];
    int16_t at_C23A56_08E6[49];
    uint8_t * at_C23A56_0948[1];
    int16_t at_C23A56_094C[55];
    uint8_t * at_C23A56_09BA[1];
    int16_t at_C23A56_09BE[3];
    uint8_t * at_C23A56_09C4[1];
    int16_t at_C23A56_09C8[2];
    uint8_t * at_C23A56_09CC[1];
    int16_t at_C23A56_09D0[26];
    uint8_t * at_C23A56_0A04[1];
    int16_t at_C23A56_0A08[76];
    uint8_t * at_C23A56_0AA0[1];
    int16_t at_C23A56_0AA4[3];
    uint8_t * at_C23A56_0AAA[1];
    int16_t at_C23A56_0AAE[2];
    uint8_t * at_C23A56_0AB2[1];
    int16_t at_C23A56_0AB6[2];
    uint8_t * at_C23A56_0ABA[1];
    int16_t at_C23A56_0ABE[1];
    uint8_t * at_C23A56_0AC0[1];
    int16_t at_C23A56_0AC4[2];
    uint8_t * at_C23A56_0AC8[1];
    int16_t at_C23A56_0ACC[104];
    uint8_t * at_C23A56_0B9C[1];
    int16_t at_C23A56_0BA0[27];
    uint8_t * at_C23A56_0BD6[1];
    int16_t at_C23A56_0BDA[18];
    uint8_t * at_C23A56_0BFE[1];
    int16_t at_C23A56_0C02[28];
    uint8_t * at_C23A56_0C3A[1];
    int16_t at_C23A56_0C3E[1];
    uint8_t * at_C23A56_0C40[1];
    int16_t at_C23A56_0C44[7];
    uint8_t * at_C23A56_0C52[1];
    int16_t at_C23A56_0C56[9];
    uint8_t * at_C23A56_0C68[1];
    int16_t at_C23A56_0C6C[1];
    uint8_t * at_C23A56_0C6E[1];
    int16_t at_C23A56_0C72[1];
    uint8_t * at_C23A56_0C74[1];
    int16_t at_C23A56_0C78[1];
    uint8_t * at_C23A56_0C7A[1];
    int16_t at_C23A56_0C7E[111];
    uint8_t * at_C23A56_0D5C[1];
    int16_t at_C23A56_0D60[1];
    uint8_t * at_C23A56_0D62[1];
    int16_t at_C23A56_0D66[115];
    uint8_t * at_C23A56_0E4C[1];
    int16_t at_C23A56_0E50[1];
    uint8_t * at_C23A56_0E52[1];
    int16_t at_C23A56_0E56[109];
    uint8_t * at_C23A56_0F30[1];
    int16_t at_C23A56_0F34[1];
    uint8_t * at_C23A56_0F36[1];
    int16_t at_C23A56_0F3A[122];
    uint8_t * at_C23A56_102E[1];
    int16_t at_C23A56_1032[1];
    uint8_t * at_C23A56_1034[1];
    int16_t at_C23A56_1038[17];
    uint8_t * at_C23A56_105A[1];
    int16_t at_C23A56_105E[1];
    uint8_t * at_C23A56_1060[1];
    int16_t at_C23A56_1064[72];
    uint8_t * at_C23A56_10F4[1];
    int16_t at_C23A56_10F8[1];
    uint8_t * at_C23A56_10FA[1];
    int16_t at_C23A56_10FE[73];
    uint8_t * at_C23A56_1190[1];
    int16_t at_C23A56_1194[1];
    uint8_t * at_C23A56_1196[1];
    int16_t at_C23A56_119A[72];
    uint8_t * at_C23A56_122A[1];
    int16_t at_C23A56_122E[1];
    uint8_t * at_C23A56_1230[1];
    int16_t at_C23A56_1234[65];
    uint8_t * at_C23A56_12B6[1];
    int16_t at_C23A56_12BA[1];
    uint8_t * at_C23A56_12BC[1];
    int16_t at_C23A56_12C0[38];
    uint8_t * at_C23A56_130C[1];
    int16_t at_C23A56_1310[1];
    uint8_t * at_C23A56_1312[1];
    int16_t at_C23A56_1316[17];
    uint8_t * at_C23A56_1338[1];
    int16_t at_C23A56_133C[2];
    uint8_t * at_C23A56_1340[1];
    int16_t at_C23A56_1344[1];
    uint8_t * at_C23A56_1346[1];
    int16_t at_C23A56_134A[52];
    uint8_t month_names[550]; /* $C24E08 */
    uint16_t month_names_226[290]; /* +502E */
    uint8_t unknown_C25272[1];
    uint8_t var_C25273; /* +5273 */
    uint8_t unknown_C25274[766];
    uint8_t slide_table[3626]; /* +5572 */
    union GAME_PACKED { int16_t at_C2639C_w[32]; uint8_t at_C2639C[64]; }; /* +639C */
    union GAME_PACKED { int16_t at_C263DC_w[39]; uint8_t at_C263DC[78]; }; /* +63DC */
    uint8_t * at_C263DC_004E[1];
    int16_t at_C263DC_0052[1];
    uint8_t * at_C263DC_0054[1];
    int16_t at_C263DC_0058[1];
    uint8_t * at_C263DC_005A[1];
    int16_t at_C263DC_005E[16];
    uint8_t * at_C263DC_007E[1];
    int16_t at_C263DC_0082[97];
    uint8_t * at_C263DC_0144[1];
    int16_t at_C263DC_0148[1];
    uint8_t * at_C263DC_014A[1];
    int16_t at_C263DC_014E[2];
    uint8_t * at_C263DC_0152[1];
    int16_t at_C263DC_0156[2];
    uint8_t * at_C263DC_015A[1];
    int16_t at_C263DC_015E[2];
    uint8_t * at_C263DC_0162[1];
    int16_t at_C263DC_0166[1];
    uint8_t * at_C263DC_0168[1];
    int16_t at_C263DC_016C[15];
    uint8_t * at_C263DC_018A[1];
    int16_t at_C263DC_018E[8];
    uint8_t * at_C263DC_019E[1];
    int16_t at_C263DC_01A2[2];
    uint8_t * at_C263DC_01A6[1];
    int16_t at_C263DC_01AA[2];
    uint8_t * at_C263DC_01AE[1];
    int16_t at_C263DC_01B2[2];
    uint8_t * at_C263DC_01B6[1];
    int16_t at_C263DC_01BA[2];
    uint8_t * at_C263DC_01BE[1];
    int16_t at_C263DC_01C2[13];
    uint8_t * at_C263DC_01DC[1];
    int16_t at_C263DC_01E0[1];
    uint8_t * at_C263DC_01E2[1];
    int16_t at_C263DC_01E6[2];
    uint8_t * at_C263DC_01EA[1];
    int16_t at_C263DC_01EE[17];
    uint8_t * at_C263DC_0210[1];
    int16_t at_C263DC_0214[16];
    uint8_t * at_C263DC_0234[1];
    int16_t at_C263DC_0238[6];
    uint8_t * at_C263DC_0244[1];
    int16_t at_C263DC_0248[2];
    uint8_t * at_C263DC_024C[1];
    int16_t at_C263DC_0250[19];
    uint8_t * at_C263DC_0276[1];
    int16_t at_C263DC_027A[2];
    uint8_t * at_C263DC_027E[1];
    int16_t at_C263DC_0282[31];
    uint8_t * at_C263DC_02C0[1];
    int16_t at_C263DC_02C4[9];
    uint8_t * at_C263DC_02D6[1];
    int16_t at_C263DC_02DA[1];
    uint8_t * at_C263DC_02DC[1];
    int16_t at_C263DC_02E0[7];
    uint8_t * at_C263DC_02EE[1];
    int16_t at_C263DC_02F2[9];
    uint8_t * at_C263DC_0304[1];
    int16_t at_C263DC_0308[1];
    uint8_t * at_C263DC_030A[1];
    int16_t at_C263DC_030E[3];
    uint8_t * at_C263DC_0314[1];
    int16_t at_C263DC_0318[5];
    uint8_t * at_C263DC_0322[1];
    int16_t at_C263DC_0326[1];
    uint8_t * at_C263DC_0328[1];
    int16_t at_C263DC_032C[10];
    uint8_t * at_C263DC_0340[1];
    int16_t at_C263DC_0344[7];
    uint8_t * at_C263DC_0352[1];
    int16_t at_C263DC_0356[34];
    uint8_t * at_C263DC_039A[1];
    int16_t at_C263DC_039E[13];
    uint8_t * at_C263DC_03B8[1];
    int16_t at_C263DC_03BC[7];
    uint8_t * at_C263DC_03CA[1];
    int16_t at_C263DC_03CE[27];
    uint8_t * at_C263DC_0404[1];
    int16_t at_C263DC_0408[33];
    uint8_t * at_C263DC_044A[1];
    int16_t at_C263DC_044E[1];
    uint8_t * at_C263DC_0450[1];
    int16_t at_C263DC_0454[100];
    uint8_t * at_C263DC_051C[1];
    int16_t at_C263DC_0520[67];
    uint8_t * at_C263DC_05A6[1];
    int16_t at_C263DC_05AA[82];
    uint8_t * at_C263DC_064E[1];
    int16_t at_C263DC_0652[87];
    uint8_t * at_C263DC_0700[1];
    int16_t at_C263DC_0704[35];
    uint8_t * at_C263DC_074A[1];
    int16_t at_C263DC_074E[3];
    uint8_t * at_C263DC_0754[1];
    int16_t at_C263DC_0758[5];
    uint8_t * at_C263DC_0762[1];
    int16_t at_C263DC_0766[30];
    uint8_t * at_C263DC_07A2[1];
    int16_t at_C263DC_07A6[126];
    uint8_t * at_C263DC_08A2[1];
    int16_t at_C263DC_08A6[46];
    uint8_t * at_C263DC_0902[1];
    int16_t at_C263DC_0906[1];
    uint8_t * at_C263DC_0908[1];
    int16_t at_C263DC_090C[8];
    uint8_t * at_C263DC_091C[1];
    int16_t at_C263DC_0920[2];
    uint8_t * at_C263DC_0924[1];
    int16_t at_C263DC_0928[19];
    uint8_t * at_C263DC_094E[1];
    int16_t at_C263DC_0952[8];
    uint8_t * at_C263DC_0962[1];
    int16_t at_C263DC_0966[2];
    uint8_t * at_C263DC_096A[1];
    int16_t at_C263DC_096E[23];
    uint8_t * at_C263DC_099C[1];
    int16_t at_C263DC_09A0[21];
    uint8_t * at_C263DC_09CA[1];
    int16_t at_C263DC_09CE[1];
    uint8_t * at_C263DC_09D0[1];
    int16_t at_C263DC_09D4[4];
    uint8_t * at_C263DC_09DC[1];
    int16_t at_C263DC_09E0[130];
    uint8_t * at_C263DC_0AE4[1];
    int16_t at_C263DC_0AE8[4];
    uint8_t * at_C263DC_0AF0[1];
    int16_t at_C263DC_0AF4[1];
    uint8_t * at_C263DC_0AF6[1];
    int16_t at_C263DC_0AFA[131];
    uint8_t * at_C263DC_0C00[1];
    int16_t at_C263DC_0C04[93];
    uint8_t * at_C263DC_0CBE[1];
    int16_t at_C263DC_0CC2[14];
    uint8_t * at_C263DC_0CDE[1];
    int16_t at_C263DC_0CE2[1];
    uint8_t * at_C263DC_0CE4[1];
    int16_t at_C263DC_0CE8[25];
    uint8_t * at_C263DC_0D1A[1];
    int16_t at_C263DC_0D1E[1];
    uint8_t * at_C263DC_0D20[1];
    int16_t at_C263DC_0D24[2];
    uint8_t * at_C263DC_0D28[1];
    int16_t at_C263DC_0D2C[36];
    uint8_t * at_C263DC_0D74[1];
    int16_t at_C263DC_0D78[2];
    uint8_t * at_C263DC_0D7C[1];
    int16_t at_C263DC_0D80[118];
    uint8_t * at_C263DC_0E6C[1];
    int16_t at_C263DC_0E70[1];
    uint8_t * at_C263DC_0E72[1];
    int16_t at_C263DC_0E76[187];
    uint8_t * at_C263DC_0FEC[1];
    int16_t at_C263DC_0FF0[2];
    uint8_t * at_C263DC_0FF4[1];
    int16_t at_C263DC_0FF8[48];
    uint8_t * at_C263DC_1058[1];
    int16_t at_C263DC_105C[1];
    uint8_t * at_C263DC_105E[1];
    int16_t at_C263DC_1062[100];
    uint8_t * at_C263DC_112A[1];
    int16_t at_C263DC_112E[1];
    uint8_t * at_C263DC_1130[1];
    int16_t at_C263DC_1134[7];
    uint8_t * at_C263DC_1142[1];
    int16_t at_C263DC_1146[7];
    uint8_t * at_C263DC_1154[1];
    int16_t at_C263DC_1158[22];
    uint8_t * at_C263DC_1184[1];
    int16_t at_C263DC_1188[1];
    uint8_t * at_C263DC_118A[1];
    int16_t at_C263DC_118E[87];
    uint8_t * at_C263DC_123C[1];
    int16_t at_C263DC_1240[350];
    uint8_t * at_C263DC_14FC[1];
    int16_t at_C263DC_1500[1];
    uint8_t * at_C263DC_1502[1];
    int16_t at_C263DC_1506[8];
    uint8_t * at_C263DC_1516[1];
    int16_t at_C263DC_151A[39];
    uint8_t * at_C263DC_1568[1];
    int16_t at_C263DC_156C[9];
    uint8_t * at_C263DC_157E[1];
    int16_t at_C263DC_1582[68];
    uint8_t * at_C263DC_160A[1];
    int16_t at_C263DC_160E[2];
    uint8_t * at_C263DC_1612[1];
    int16_t at_C263DC_1616[1];
    uint8_t * at_C263DC_1618[1];
    int16_t at_C263DC_161C[14];
    uint8_t * at_C263DC_1638[1];
    int16_t at_C263DC_163C[5];
    uint8_t * at_C263DC_1646[1];
    int16_t at_C263DC_164A[9];
    uint8_t * at_C263DC_165C[1];
    int16_t at_C263DC_1660[1];
    uint8_t * at_C263DC_1662[1];
    int16_t at_C263DC_1666[16];
    uint8_t * at_C263DC_1686[1];
    int16_t at_C263DC_168A[7];
    uint8_t * at_C263DC_1698[1];
    int16_t at_C263DC_169C[2];
    uint8_t * at_C263DC_16A0[1];
    int16_t at_C263DC_16A4[34];
    uint8_t * at_C263DC_16E8[1];
    int16_t at_C263DC_16EC[2];
    uint8_t * at_C263DC_16F0[1];
    int16_t at_C263DC_16F4[2];
    uint8_t * at_C263DC_16F8[1];
    int16_t at_C263DC_16FC[3];
    uint8_t * at_C263DC_1702[1];
    int16_t at_C263DC_1706[2];
    uint8_t * at_C263DC_170A[1];
    int16_t at_C263DC_170E[2];
    uint8_t * at_C263DC_1712[1];
    int16_t at_C263DC_1716[2];
    uint8_t * at_C263DC_171A[1];
    int16_t at_C263DC_171E[17];
    uint8_t * at_C263DC_1740[1];
    int16_t at_C263DC_1744[19];
    uint8_t * at_C263DC_176A[1];
    int16_t at_C263DC_176E[37];
    uint8_t * at_C263DC_17B8[1];
    int16_t at_C263DC_17BC[7];
    uint8_t * at_C263DC_17CA[1];
    int16_t at_C263DC_17CE[64];
    uint8_t * at_C263DC_184E[1];
    int16_t at_C263DC_1852[4];
    uint8_t * at_C263DC_185A[1];
    int16_t at_C263DC_185E[6];
    uint8_t * at_C263DC_186A[1];
    int16_t at_C263DC_186E[15];
    uint8_t * at_C263DC_188C[1];
    int16_t at_C263DC_1890[61];
    uint8_t * at_C263DC_190A[1];
    int16_t at_C263DC_190E[10];
    uint8_t * at_C263DC_1922[1];
    int16_t at_C263DC_1926[2];
    uint8_t * at_C263DC_192A[1];
    int16_t at_C263DC_192E[13];
    int8_t var_C27D24[1024]; /* $C27D24 */
    /* The grid projection tables: a record count, a bounds limit and (x, y, kind) word triples, by distance. */
    struct GAME_PACKED { int16_t count, bounds_limit; int16_t records[96][3]; } grid_table_near; /* $C28124 */
    struct GAME_PACKED { int16_t count, bounds_limit; int16_t records[80][3]; } grid_table_mid; /* $C28368 */
    struct GAME_PACKED { int16_t count, bounds_limit; int16_t records[64][3]; } grid_table_far; /* $C2854C */
    int16_t grid_pairs[1088]; /* $C286D0: the corner offset pairs the negative record kinds select */
    int16_t origin_matrix_table[30]; /* +8F50: six-byte rows of three words */
    int16_t origin_matrix_class_11[30]; /* +8F8C */
    int16_t origin_matrix_class_14[30]; /* +8FC8 */
    int16_t origin_matrix_class_30[30]; /* +9004 */
    uint8_t at_C29040[1440]; /* +9040 */
    int16_t view_parameter_table[160]; /* +95E0: word offsets to five-word view parameter sets ($C28800) */
    union GAME_PACKED {
        uint32_t zone_areas;
        int16_t zone_areas_word;
        uint32_t longs[4]; /* the zone area table: +9720 .. +972C */
        uint8_t *pointers[4];
    } u9720; /* +9720 */
    int16_t unknown_C29730[81]; /* the zone boxes and exits, words */
    union GAME_PACKED {
        int16_t scene_dispatch_table; /* +97D2: mode/variant stream-offset table ($C28760) */
        uint8_t scene_dispatch_table_byte; /* +97D2: mode/variant stream-offset table ($C28760) */
        struct GAME_PACKED {
            int16_t w_0000[919];
            uint8_t b_072E[5318];
            uint8_t * w_1BF4[1];
            uint8_t b_1BF8[6];
            uint8_t * w_1BFE[1];
            uint8_t b_1C02[8];
            uint8_t * w_1C0A[1];
            uint8_t b_1C0E[4];
            uint8_t * w_1C12[1];
            uint8_t b_1C16[2];
            uint8_t * w_1C18[1];
            uint8_t b_1C1C[4];
            uint8_t * w_1C20[1];
            uint8_t b_1C24[4];
            uint8_t * w_1C28[1];
            uint8_t b_1C2C[2];
            uint8_t * w_1C2E[1];
            uint8_t b_1C32[6];
            uint8_t * w_1C38[1];
            uint8_t b_1C3C[4];
            uint8_t * w_1C40[1];
            uint8_t b_1C44[4];
            uint8_t * w_1C48[1];
            uint8_t b_1C4C[4];
            uint8_t * w_1C50[1];
            uint8_t b_1C54[4];
            uint8_t * w_1C58[1];
            uint8_t b_1C5C[2];
            uint8_t * w_1C5E[1];
            uint8_t b_1C62[6];
            uint8_t * w_1C68[1];
            uint8_t b_1C6C[4];
            uint8_t * w_1C70[1];
            uint8_t b_1C74[4];
            uint8_t * w_1C78[1];
            uint8_t b_1C7C[44];
            uint8_t * w_1CA8[1];
            uint8_t b_1CAC[36];
            uint8_t * w_1CD0[1];
            uint8_t b_1CD4[66];
            uint8_t * w_1D16[1];
            uint8_t b_1D1A[56];
            uint8_t * w_1D52[1];
            uint8_t b_1D56[2];
            uint8_t * w_1D58[1];
            uint8_t b_1D5C[2];
            uint8_t * w_1D5E[1];
            uint8_t b_1D62[4];
            uint8_t * w_1D66[1];
            uint8_t b_1D6A[4];
            uint8_t * w_1D6E[1];
            uint8_t b_1D72[6];
            uint8_t * w_1D78[1];
            uint8_t b_1D7C[2];
            uint8_t * w_1D7E[1];
            uint8_t b_1D82[6];
            uint8_t * w_1D88[1];
            uint8_t b_1D8C[8];
            uint8_t * w_1D94[1];
            uint8_t b_1D98[4];
            uint8_t * w_1D9C[1];
            uint8_t b_1DA0[12];
            uint8_t * w_1DAC[1];
            uint8_t b_1DB0[4];
            uint8_t * w_1DB4[1];
            uint8_t b_1DB8[4];
            uint8_t * w_1DBC[1];
            uint8_t b_1DC0[48];
            uint8_t * w_1DF0[1];
            uint8_t b_1DF4[14];
            uint8_t * w_1E02[1];
            uint8_t b_1E06[14];
            uint8_t * w_1E14[1];
            uint8_t b_1E18[8];
            uint8_t * w_1E20[1];
            uint8_t b_1E24[2];
            uint8_t * w_1E26[1];
            uint8_t b_1E2A[30];
            uint8_t * w_1E48[1];
            uint8_t b_1E4C[36];
            uint8_t * w_1E70[1];
            uint8_t b_1E74[2];
            uint8_t * w_1E76[1];
            uint8_t b_1E7A[60];
            uint8_t * w_1EB6[1];
            uint8_t b_1EBA[14];
            uint8_t * w_1EC8[1];
            uint8_t b_1ECC[14];
            uint8_t * w_1EDA[1];
            uint8_t b_1EDE[8];
            uint8_t * w_1EE6[1];
            uint8_t b_1EEA[2];
            uint8_t * w_1EEC[1];
            uint8_t b_1EF0[30];
            uint8_t * w_1F0E[1];
            uint8_t b_1F12[34];
            uint8_t * w_1F34[1];
            uint8_t b_1F38[2];
            uint8_t * w_1F3A[1];
            uint8_t b_1F3E[36];
            uint8_t * w_1F62[1];
            uint8_t b_1F66[44];
            uint8_t * w_1F92[1];
            uint8_t b_1F96[10];
            uint8_t * w_1FA0[1];
            uint8_t b_1FA4[8];
            uint8_t * w_1FAC[1];
            uint8_t b_1FB0[24];
            uint8_t * w_1FC8[1];
            uint8_t b_1FCC[24];
            uint8_t * w_1FE4[1];
            uint8_t b_1FE8[6];
            uint8_t * w_1FEE[1];
            uint8_t b_1FF2[32];
            int16_t marker_shape_offsets[16]; /* +2012: C2B952's marker shapes, offsets from the table start to byte-triple streams */
            uint8_t b_2032[294];
            uint8_t * w_2158[1];
            uint8_t b_215C[6];
            uint8_t * w_2162[1];
            uint8_t b_2166[2];
            uint8_t * w_2168[1];
            uint8_t b_216C[6];
            uint8_t * w_2172[1];
            uint8_t b_2176[14];
            uint8_t * w_2184[1];
            uint8_t b_2188[18];
            uint8_t * w_219A[1];
            uint8_t b_219E[4];
            uint8_t * w_21A2[1];
            uint8_t b_21A6[2];
            uint8_t * w_21A8[1];
            uint8_t b_21AC[4];
            uint8_t * w_21B0[1];
            uint8_t b_21B4[6];
            uint8_t * w_21BA[1];
            uint8_t b_21BE[2];
            uint8_t * w_21C0[1];
            uint8_t b_21C4[4];
            uint8_t * w_21C8[1];
            uint8_t b_21CC[30];
            uint8_t * w_21EA[1];
            uint8_t b_21EE[2];
            uint8_t * w_21F0[1];
            uint8_t b_21F4[6];
            uint8_t * w_21FA[1];
            uint8_t b_21FE[2];
            uint8_t * w_2200[1];
            uint8_t b_2204[180];
            uint8_t * w_22B8[1];
            uint8_t b_22BC[6];
            uint8_t * w_22C2[1];
            uint8_t b_22C6[74];
            uint8_t * w_2310[1];
            uint8_t b_2314[18];
        } typed;
        uint8_t bytes[8998];
    } u97D2; /* +97D2 */
    uint32_t action_table[40]; /* +BAF8: action index -> transfer target ($C2BAF8) */
    union GAME_PACKED { int16_t route_table_w[2121]; uint8_t route_table[4242]; }; /* +BB98 */
    int16_t turn_rate_tables[5][11]; /* +CC2A: five 11-word rate tables ($C2CC2A, $C2CC40, $C2CC56, $C2CC6C, $C2CC82) */
    uint8_t unknown_C2CC98[454];
    union GAME_PACKED { int16_t at_C2CE5E_w[48]; uint8_t at_C2CE5E[96]; }; /* +CE5E */
    uint32_t shape_point_lists[8]; /* +CEBE: pointers to the point lists below */
    int16_t shape_point_data[72]; /* +CEDE: the lists' (x, y, z) word points */
    uint8_t at_C2CF6E[39]; /* +CF6E */
    uint8_t at_C2CF95[39]; /* +CF95 */
    uint8_t at_C2CFBC[39]; /* +CFBC */
    uint8_t at_C2CFE3[30]; /* +CFE3 */
    uint8_t at_C2D001[12]; /* +D001 */
    uint8_t at_C2D00D[12]; /* +D00D */
    uint8_t at_C2D019[12]; /* +D019 */
    uint8_t at_C2D025[12]; /* +D025 */
    uint8_t at_C2D031[13]; /* +D031 */
    uint16_t shape_point_sets[1602]; /* $C2D03E */
    int16_t matrix_route_table[33]; /* $C2DCC2 */
    int16_t matrix_route_special_table[223]; /* $C2DD04 */
    int16_t matrix_depth_scale_table[2624]; /* +DEC2: word scale table selected by $C2DD4E */
    uint16_t var_C2F342[36]; /* +F342 */
    uint16_t var_C2F38A[494]; /* +F38A */
    uint16_t pixel_masks[16]; /* +F766: one pixel at x & 15 */
    uint8_t unknown_C2F786[64];
    uint16_t pair_masks[16]; /* $C2F7C6: two pixels ending at x & 15 */
    uint8_t unknown_C2F7E6[2074];
    /* $C30000 */
    uint8_t unknown_C30000[1874];
    uint32_t frame_plane_images[148]; /* +752 */
    uint8_t *panel_image; /* +9A2 */
    uint8_t panel_plane_images[60]; /* +9A6 */
    union GAME_PACKED { int16_t at_C309E2_w[5]; uint8_t at_C309E2[10]; }; /* +9E2 */
    union GAME_PACKED { int16_t at_C309EC_w[11]; uint8_t at_C309EC[22]; }; /* +9EC */
    uint8_t * at_C309EC_0016[1];
    int16_t at_C309EC_001A[2];
    uint8_t * at_C309EC_001E[1];
    int16_t at_C309EC_0022[1];
    uint8_t * at_C309EC_0024[1];
    int16_t at_C309EC_0028[1];
    uint8_t * at_C309EC_002A[1];
    int16_t at_C309EC_002E[10];
    uint8_t * at_C309EC_0042[1];
    int16_t at_C309EC_0046[3];
    uint8_t * at_C309EC_004C[1];
    int16_t at_C309EC_0050[7];
    uint8_t * at_C309EC_005E[1];
    int16_t at_C309EC_0062[9];
    uint8_t * at_C309EC_0074[1];
    int16_t at_C309EC_0078[3];
    uint8_t * at_C309EC_007E[1];
    int16_t at_C309EC_0082[5];
    uint8_t * at_C309EC_008C[1];
    int16_t at_C309EC_0090[3];
    uint8_t * at_C309EC_0096[1];
    int16_t at_C309EC_009A[4];
    uint8_t * at_C309EC_00A2[1];
    int16_t at_C309EC_00A6[4];
    uint8_t * at_C309EC_00AE[1];
    int16_t at_C309EC_00B2[38];
    uint8_t * at_C309EC_00FE[1];
    int16_t at_C309EC_0102[7];
    uint8_t * at_C309EC_0110[1];
    int16_t at_C309EC_0114[3];
    uint8_t * at_C309EC_011A[1];
    int16_t at_C309EC_011E[4];
    uint8_t * at_C309EC_0126[1];
    int16_t at_C309EC_012A[6];
    uint8_t * at_C309EC_0136[1];
    int16_t at_C309EC_013A[7];
    uint8_t * at_C309EC_0148[1];
    int16_t at_C309EC_014C[6];
    uint8_t * at_C309EC_0158[1];
    int16_t at_C309EC_015C[4];
    uint8_t * at_C309EC_0164[1];
    int16_t at_C309EC_0168[5];
    uint8_t * at_C309EC_0172[1];
    int16_t at_C309EC_0176[2];
    uint8_t * at_C309EC_017A[1];
    int16_t at_C309EC_017E[3];
    uint8_t * at_C309EC_0184[1];
    int16_t at_C309EC_0188[7];
    uint8_t * at_C309EC_0196[1];
    int16_t at_C309EC_019A[7];
    uint8_t * at_C309EC_01A8[1];
    int16_t at_C309EC_01AC[1];
    uint8_t * at_C309EC_01AE[1];
    int16_t at_C309EC_01B2[1];
    uint8_t * at_C309EC_01B4[1];
    int16_t at_C309EC_01B8[6];
    uint8_t * at_C309EC_01C4[1];
    int16_t at_C309EC_01C8[3];
    uint8_t * at_C309EC_01CE[1];
    int16_t at_C309EC_01D2[1];
    uint8_t * at_C309EC_01D4[1];
    int16_t at_C309EC_01D8[1];
    uint8_t * at_C309EC_01DA[1];
    int16_t at_C309EC_01DE[2];
    uint8_t * at_C309EC_01E2[1];
    int16_t at_C309EC_01E6[12];
    uint8_t * at_C309EC_01FE[1];
    int16_t at_C309EC_0202[6];
    uint8_t * at_C309EC_020E[1];
    int16_t at_C309EC_0212[1];
    uint8_t * at_C309EC_0214[1];
    int16_t at_C309EC_0218[15];
    uint8_t * at_C309EC_0236[1];
    int16_t at_C309EC_023A[2];
    uint8_t * at_C309EC_023E[1];
    int16_t at_C309EC_0242[12];
    uint8_t * at_C309EC_025A[1];
    int16_t at_C309EC_025E[6];
    uint8_t * at_C309EC_026A[1];
    int16_t at_C309EC_026E[12];
    uint8_t * at_C309EC_0286[1];
    int16_t at_C309EC_028A[2];
    uint8_t * at_C309EC_028E[1];
    int16_t at_C309EC_0292[12];
    uint8_t * at_C309EC_02AA[1];
    int16_t at_C309EC_02AE[6];
    uint8_t * at_C309EC_02BA[1];
    int16_t at_C309EC_02BE[3];
    uint8_t * at_C309EC_02C4[1];
    int16_t at_C309EC_02C8[9];
    uint8_t * at_C309EC_02DA[1];
    int16_t at_C309EC_02DE[19];
    uint8_t * at_C309EC_0304[1];
    int16_t at_C309EC_0308[23];
    uint32_t mode_masks[346]; /* $C30D22 */
    union GAME_PACKED { int16_t postflight_tuples_w[10]; uint8_t postflight_tuples[20]; }; /* $C3128A */
    uint8_t * postflight_tuples_0014[1];
    int16_t postflight_tuples_0018[5];
    uint8_t * postflight_tuples_0022[1];
    int16_t postflight_tuples_0026[5];
    uint8_t * postflight_tuples_0030[1];
    int16_t postflight_tuples_0034[5];
    uint8_t * postflight_tuples_003E[1];
    int16_t postflight_tuples_0042[1];
    uint8_t * postflight_tuples_0044[1];
    int16_t postflight_tuples_0048[2];
    uint8_t * postflight_tuples_004C[1];
    int16_t postflight_tuples_0050[4];
    uint8_t * postflight_tuples_0058[1];
    int16_t postflight_tuples_005C[5];
    uint8_t * postflight_tuples_0066[1];
    int16_t postflight_tuples_006A[5];
    uint8_t * postflight_tuples_0074[1];
    int16_t postflight_tuples_0078[1];
    uint8_t * postflight_tuples_007A[1];
    int16_t postflight_tuples_007E[1];
    uint8_t * postflight_tuples_0080[1];
    int16_t postflight_tuples_0084[5];
    uint8_t * postflight_tuples_008E[1];
    int16_t postflight_tuples_0092[7];
    uint8_t * postflight_tuples_00A0[1];
    int16_t postflight_tuples_00A4[2];
    uint8_t * postflight_tuples_00A8[1];
    int16_t postflight_tuples_00AC[1];
    uint8_t * postflight_tuples_00AE[1];
    int16_t postflight_tuples_00B2[3];
    uint8_t * postflight_tuples_00B8[1];
    int16_t postflight_tuples_00BC[7];
    uint8_t * postflight_tuples_00CA[1];
    int16_t postflight_tuples_00CE[1];
    uint8_t * postflight_tuples_00D0[1];
    int16_t postflight_tuples_00D4[3];
    uint8_t * postflight_tuples_00DA[1];
    int16_t postflight_tuples_00DE[3];
    uint8_t * postflight_tuples_00E4[1];
    int16_t postflight_tuples_00E8[1];
    uint8_t * postflight_tuples_00EA[1];
    int16_t postflight_tuples_00EE[3];
    uint8_t * postflight_tuples_00F4[1];
    int16_t postflight_tuples_00F8[3];
    uint8_t * postflight_tuples_00FE[1];
    int16_t postflight_tuples_0102[1];
    uint8_t * postflight_tuples_0104[1];
    int16_t postflight_tuples_0108[1];
    uint8_t * postflight_tuples_010A[1];
    int16_t postflight_tuples_010E[3];
    uint8_t * postflight_tuples_0114[1];
    int16_t postflight_tuples_0118[1];
    uint8_t * postflight_tuples_011A[1];
    int16_t postflight_tuples_011E[5];
    uint8_t * postflight_tuples_0128[1];
    int16_t postflight_tuples_012C[12];
    uint8_t * postflight_tuples_0144[1];
    int16_t postflight_tuples_0148[5];
    uint8_t * postflight_tuples_0152[1];
    int16_t postflight_tuples_0156[6];
    uint8_t * postflight_tuples_0162[1];
    int16_t postflight_tuples_0166[1];
    uint8_t * postflight_tuples_0168[1];
    int16_t postflight_tuples_016C[1];
    uint8_t * postflight_tuples_016E[1];
    int16_t postflight_tuples_0172[2];
    uint8_t * postflight_tuples_0176[1];
    int16_t postflight_tuples_017A[1];
    uint8_t * postflight_tuples_017C[1];
    int16_t postflight_tuples_0180[31];
    uint8_t * postflight_tuples_01BE[1];
    int16_t postflight_tuples_01C2[2];
    uint8_t * postflight_tuples_01C6[1];
    int16_t postflight_tuples_01CA[37];
    uint8_t * postflight_tuples_0214[1];
    int16_t postflight_tuples_0218[35];
    uint8_t * postflight_tuples_025E[1];
    int16_t postflight_tuples_0262[5];
    uint8_t * postflight_tuples_026C[1];
    int16_t postflight_tuples_0270[2];
    uint8_t * postflight_tuples_0274[1];
    int16_t postflight_tuples_0278[3];
    uint8_t * postflight_tuples_027E[1];
    int16_t postflight_tuples_0282[4];
    uint8_t * postflight_tuples_028A[1];
    int16_t postflight_tuples_028E[34];
    uint8_t * postflight_tuples_02D2[1];
    int16_t postflight_tuples_02D6[7];
    uint8_t * postflight_tuples_02E4[1];
    int16_t postflight_tuples_02E8[3];
    uint8_t * postflight_tuples_02EE[1];
    int16_t postflight_tuples_02F2[6];
    uint8_t * postflight_tuples_02FE[1];
    int16_t postflight_tuples_0302[7];
    uint8_t * postflight_tuples_0310[1];
    int16_t postflight_tuples_0314[3];
    uint8_t * postflight_tuples_031A[1];
    int16_t postflight_tuples_031E[14];
    uint8_t * postflight_tuples_033A[1];
    int16_t postflight_tuples_033E[1];
    uint8_t * postflight_tuples_0340[1];
    int16_t postflight_tuples_0344[37];
    uint8_t * postflight_tuples_038E[1];
    int16_t postflight_tuples_0392[13];
    uint8_t * postflight_tuples_03AC[1];
    int16_t postflight_tuples_03B0[5];
    uint8_t * postflight_tuples_03BA[1];
    int16_t postflight_tuples_03BE[3];
    uint8_t * postflight_tuples_03C4[1];
    int16_t postflight_tuples_03C8[4];
    uint8_t * postflight_tuples_03D0[1];
    int16_t postflight_tuples_03D4[46];
    uint8_t * postflight_tuples_0430[1];
    int16_t postflight_tuples_0434[2];
    uint8_t * postflight_tuples_0438[1];
    int16_t postflight_tuples_043C[2];
    uint8_t * postflight_tuples_0440[1];
    int16_t postflight_tuples_0444[2];
    uint8_t * postflight_tuples_0448[1];
    int16_t postflight_tuples_044C[3];
    uint8_t * postflight_tuples_0452[1];
    int16_t postflight_tuples_0456[8];
    uint8_t * postflight_tuples_0466[1];
    int16_t postflight_tuples_046A[8];
    uint8_t * postflight_tuples_047A[1];
    int16_t postflight_tuples_047E[16];
    uint8_t * postflight_tuples_049E[1];
    int16_t postflight_tuples_04A2[3];
    uint8_t * postflight_tuples_04A8[1];
    int16_t postflight_tuples_04AC[13];
    uint8_t * postflight_tuples_04C6[1];
    int16_t postflight_tuples_04CA[9];
    uint8_t * postflight_tuples_04DC[1];
    int16_t postflight_tuples_04E0[11];
    uint8_t * postflight_tuples_04F6[1];
    int16_t postflight_tuples_04FA[18];
    uint8_t * postflight_tuples_051E[1];
    int16_t postflight_tuples_0522[2];
    uint8_t * postflight_tuples_0526[1];
    int16_t postflight_tuples_052A[9];
    uint8_t * postflight_tuples_053C[1];
    int16_t postflight_tuples_0540[7];
    uint8_t * postflight_tuples_054E[1];
    int16_t postflight_tuples_0552[7];
    uint8_t * postflight_tuples_0560[1];
    int16_t postflight_tuples_0564[2];
    uint8_t * postflight_tuples_0568[1];
    int16_t postflight_tuples_056C[6];
    uint8_t * postflight_tuples_0578[1];
    int16_t postflight_tuples_057C[1];
    uint8_t * postflight_tuples_057E[1];
    int16_t postflight_tuples_0582[1];
    uint8_t * postflight_tuples_0584[1];
    int16_t postflight_tuples_0588[3];
    uint8_t * postflight_tuples_058E[1];
    int16_t postflight_tuples_0592[1];
    uint8_t * postflight_tuples_0594[1];
    int16_t postflight_tuples_0598[2];
    uint8_t * postflight_tuples_059C[1];
    int16_t postflight_tuples_05A0[7];
    uint8_t * postflight_tuples_05AE[1];
    int16_t postflight_tuples_05B2[8];
    uint8_t * postflight_tuples_05C2[1];
    int16_t postflight_tuples_05C6[1];
    uint8_t * postflight_tuples_05C8[1];
    int16_t postflight_tuples_05CC[20];
    uint8_t * postflight_tuples_05F4[1];
    int16_t postflight_tuples_05F8[21];
    uint8_t * postflight_tuples_0622[1];
    int16_t postflight_tuples_0626[2];
    uint8_t * postflight_tuples_062A[1];
    int16_t postflight_tuples_062E[2];
    uint8_t * postflight_tuples_0632[1];
    int16_t postflight_tuples_0636[2];
    uint8_t * postflight_tuples_063A[1];
    int16_t postflight_tuples_063E[3];
    uint8_t * postflight_tuples_0644[1];
    int16_t postflight_tuples_0648[2];
    uint8_t * postflight_tuples_064C[1];
    int16_t postflight_tuples_0650[7];
    uint8_t * postflight_tuples_065E[1];
    int16_t postflight_tuples_0662[2];
    uint8_t * postflight_tuples_0666[1];
    int16_t postflight_tuples_066A[6];
    uint8_t layout_load[12]; /* $C31900 */
    union GAME_PACKED { int16_t layout_load_g_w[6]; uint8_t layout_load_g[12]; }; /* $C3190C */
    union GAME_PACKED { int16_t layout_g_w[2]; uint8_t layout_g[4]; }; /* $C31918 */
    union GAME_PACKED { int16_t layout_status_w[6]; uint8_t layout_status[12]; }; /* $C3191C */
    union GAME_PACKED { int16_t layout_altitude_w[16]; uint8_t layout_altitude[32]; }; /* $C31928 */
    union GAME_PACKED { int16_t layout_speed_w[8]; uint8_t layout_speed[16]; }; /* $C31948 */
    union GAME_PACKED { int16_t layout_speed_c_w[14]; uint8_t layout_speed_c[28]; }; /* $C31958 */
    union GAME_PACKED { int16_t layout_heading_w[12]; uint8_t layout_heading[24]; }; /* $C31974 */
    union GAME_PACKED { int16_t layout_three_w[4]; uint8_t layout_three[8]; }; /* $C3198C */
    union GAME_PACKED { int16_t layout_five_w[2]; uint8_t layout_five[4]; }; /* $C31994 */
    union GAME_PACKED { int16_t layout_eight_w[66]; uint8_t layout_eight[132]; }; /* $C31998 */
    union GAME_PACKED { int16_t layout_zoom_w[4]; uint8_t layout_zoom[8]; }; /* $C31A1C */
    union GAME_PACKED { int16_t layout_grid_x_w[10]; uint8_t layout_grid_x[20]; }; /* $C31A24 */
    union GAME_PACKED { int16_t layout_grid_z_w[10]; uint8_t layout_grid_z[20]; }; /* $C31A38 */
    union GAME_PACKED { int16_t at_C31A4C_w[521]; uint8_t at_C31A4C[1042]; }; /* $C31A4C */
    uint8_t text_g[1]; /* $C31E5E */
    uint8_t text_in_range[6]; /* $C31E5F */
    uint8_t text_shoot[2131]; /* $C31E65 */
    uint8_t text_blank[27]; /* $C326B8 */
    uint8_t text_alt[5]; /* $C326D3 */
    uint8_t text_hdg[5]; /* $C326D8 */
    uint8_t text_spd[5]; /* $C326DD */
    uint8_t text_mig29[7]; /* $C326E2 */
    uint8_t text_mig25[7]; /* $C326E9 */
    uint8_t text_af1[7]; /* $C326F0 */
    uint8_t text_f16[7]; /* $C326F7 */
    uint8_t text_cruise[7]; /* $C326FE */
    uint8_t text_no_sig[7]; /* $C32705 */
    uint8_t text_707[7]; /* $C3270C */
    uint8_t text_767[2747]; /* $C32713 */
    uint8_t key_table[138]; /* $C331CE */
    uint8_t layout_altitude_tick[12]; /* $C33258 */
    uint8_t layout_speed_tick[12]; /* $C33264 */
    union GAME_PACKED { int16_t layout_altitude_value_w[14]; uint8_t layout_altitude_value[28]; }; /* $C33270 */
    union GAME_PACKED { int16_t layout_altitude_label_w[4]; uint8_t layout_altitude_label[8]; }; /* $C3328C */
    union GAME_PACKED { int16_t layout_speed_value_w[10]; uint8_t layout_speed_value[20]; }; /* $C33294 */
    union GAME_PACKED { int16_t layout_speed_label_w[7]; uint8_t layout_speed_label[14]; }; /* $C332A8 */
    uint8_t * layout_speed_label_000E[1];
    int16_t layout_speed_label_0012[4];
    uint8_t * layout_speed_label_001A[1];
    int16_t layout_speed_label_001E[1];
    uint8_t * layout_speed_label_0020[1];
    int16_t layout_speed_label_0024[10];
    uint8_t * layout_speed_label_0038[1];
    int16_t layout_speed_label_003C[1];
    uint8_t * layout_speed_label_003E[1];
    int16_t layout_speed_label_0042[2];
    uint8_t * layout_speed_label_0046[1];
    int16_t layout_speed_label_004A[9];
    uint8_t * layout_speed_label_005C[1];
    int16_t layout_speed_label_0060[9];
    uint8_t * layout_speed_label_0072[1];
    int16_t layout_speed_label_0076[2];
    uint8_t * layout_speed_label_007A[1];
    int16_t layout_speed_label_007E[3];
    uint8_t * layout_speed_label_0084[1];
    int16_t layout_speed_label_0088[6];
    uint8_t * layout_speed_label_0094[1];
    int16_t layout_speed_label_0098[6];
    uint8_t * layout_speed_label_00A4[1];
    int16_t layout_speed_label_00A8[7];
    uint8_t * layout_speed_label_00B6[1];
    int16_t layout_speed_label_00BA[4];
    uint8_t * layout_speed_label_00C2[1];
    int16_t layout_speed_label_00C6[3];
    uint8_t * layout_speed_label_00CC[1];
    int16_t layout_speed_label_00D0[1];
    uint8_t * layout_speed_label_00D2[1];
    int16_t layout_speed_label_00D6[1];
    uint8_t * layout_speed_label_00D8[1];
    int16_t layout_speed_label_00DC[1];
    uint8_t * layout_speed_label_00DE[1];
    int16_t layout_speed_label_00E2[2];
    uint8_t * layout_speed_label_00E6[1];
    int16_t layout_speed_label_00EA[22];
    uint8_t * layout_speed_label_0116[1];
    int16_t layout_speed_label_011A[5];
    uint8_t * layout_speed_label_0124[1];
    int16_t layout_speed_label_0128[1];
    uint8_t * layout_speed_label_012A[1];
    int16_t layout_speed_label_012E[10];
    uint8_t * layout_speed_label_0142[1];
    int16_t layout_speed_label_0146[3];
    uint8_t * layout_speed_label_014C[1];
    int16_t layout_speed_label_0150[12];
    uint8_t * layout_speed_label_0168[1];
    int16_t layout_speed_label_016C[2];
    uint8_t altitude_label[554]; /* $C33418 */
    uint8_t speed_label[14]; /* $C33642 */
    uint8_t * speed_label_000E[1];
    uint8_t speed_label_0012[2];
    uint8_t * speed_label_0014[1];
    uint8_t speed_label_0018[2];
    uint8_t * speed_label_001A[1];
    uint8_t speed_label_001E[46];
    uint8_t * speed_label_004C[1];
    uint8_t speed_label_0050[2];
    uint8_t * speed_label_0052[1];
    uint8_t speed_label_0056[2];
    uint8_t * speed_label_0058[1];
    uint8_t speed_label_005C[8];
    uint8_t * speed_label_0064[1];
    uint8_t speed_label_0068[2];
    uint8_t * speed_label_006A[1];
    uint8_t speed_label_006E[2];
    uint8_t * speed_label_0070[1];
    uint8_t speed_label_0074[2];
    uint8_t * speed_label_0076[1];
    uint8_t speed_label_007A[2];
    uint8_t * speed_label_007C[1];
    uint8_t speed_label_0080[2];
    uint8_t * speed_label_0082[1];
    uint8_t speed_label_0086[14];
    uint8_t * speed_label_0094[1];
    uint8_t speed_label_0098[2];
    uint8_t * speed_label_009A[1];
    uint8_t speed_label_009E[32];
    uint8_t * speed_label_00BE[1];
    uint8_t speed_label_00C2[2];
    uint8_t * speed_label_00C4[1];
    uint8_t speed_label_00C8[18];
    uint8_t * speed_label_00DA[1];
    uint8_t speed_label_00DE[2];
    uint8_t * speed_label_00E0[1];
    uint8_t speed_label_00E4[24];
    uint8_t * speed_label_00FC[1];
    uint8_t speed_label_0100[2];
    uint8_t * speed_label_0102[1];
    uint8_t speed_label_0106[20];
    uint8_t * speed_label_011A[1];
    uint8_t speed_label_011E[2];
    uint8_t * speed_label_0120[1];
    uint8_t speed_label_0124[46];
    uint8_t * speed_label_0152[1];
    uint8_t speed_label_0156[18];
    uint8_t * speed_label_0168[1];
    uint8_t speed_label_016C[2];
    uint8_t * speed_label_016E[1];
    uint8_t speed_label_0172[10];
    uint8_t * speed_label_017C[1];
    uint8_t speed_label_0180[4];
    uint8_t * speed_label_0184[1];
    uint8_t speed_label_0188[6];
    uint8_t * speed_label_018E[1];
    uint8_t speed_label_0192[4];
    uint8_t * speed_label_0196[1];
    uint8_t speed_label_019A[10];
    uint8_t * speed_label_01A4[1];
    uint8_t speed_label_01A8[6];
    uint8_t * speed_label_01AE[1];
    uint8_t speed_label_01B2[4];
    uint8_t * speed_label_01B6[1];
    uint8_t speed_label_01BA[2];
    uint8_t * speed_label_01BC[1];
    uint8_t speed_label_01C0[2];
    uint8_t * speed_label_01C2[1];
    uint8_t speed_label_01C6[12];
    uint8_t * speed_label_01D2[1];
    uint8_t speed_label_01D6[2];
    uint8_t * speed_label_01D8[1];
    uint8_t speed_label_01DC[2];
    uint8_t * speed_label_01DE[1];
    uint8_t speed_label_01E2[28];
    uint8_t * speed_label_01FE[1];
    uint8_t speed_label_0202[2];
    uint8_t * speed_label_0204[1];
    uint8_t speed_label_0208[2];
    uint8_t * speed_label_020A[1];
    uint8_t speed_label_020E[18];
    uint8_t * speed_label_0220[1];
    uint8_t speed_label_0224[2];
    uint8_t * speed_label_0226[1];
    uint8_t speed_label_022A[2];
    uint8_t * speed_label_022C[1];
    uint8_t speed_label_0230[2];
    uint8_t * speed_label_0232[1];
    uint8_t speed_label_0236[2];
    uint8_t * speed_label_0238[1];
    uint8_t speed_label_023C[2];
    uint8_t * speed_label_023E[1];
    uint8_t speed_label_0242[16];
    uint8_t * speed_label_0252[1];
    uint8_t speed_label_0256[4];
    uint8_t * speed_label_025A[1];
    uint8_t speed_label_025E[16];
    uint8_t * speed_label_026E[1];
    uint8_t speed_label_0272[2];
    uint8_t * speed_label_0274[1];
    uint8_t speed_label_0278[14];
    uint8_t * speed_label_0286[1];
    uint8_t speed_label_028A[2];
    uint8_t * speed_label_028C[1];
    uint8_t speed_label_0290[16];
    uint8_t * speed_label_02A0[1];
    uint8_t speed_label_02A4[4];
    uint8_t * speed_label_02A8[1];
    uint8_t speed_label_02AC[2];
    uint8_t * speed_label_02AE[1];
    uint8_t speed_label_02B2[16];
    uint8_t * speed_label_02C2[1];
    uint8_t speed_label_02C6[2];
    uint8_t * speed_label_02C8[1];
    uint8_t speed_label_02CC[8];
    uint8_t * speed_label_02D4[1];
    uint8_t speed_label_02D8[12];
    uint8_t * speed_label_02E4[1];
    uint8_t speed_label_02E8[2];
    uint8_t * speed_label_02EA[1];
    uint8_t speed_label_02EE[12];
    uint8_t * speed_label_02FA[1];
    uint8_t speed_label_02FE[20];
    uint8_t * speed_label_0312[1];
    int16_t speed_label_0316[63]; /* layout words (after a code stub) that the heading tape reaches by negative offsets */
    int16_t speed_label_0394[32];
    union GAME_PACKED { int16_t layout_heading_tick_w[97]; uint8_t layout_heading_tick[194]; }; /* $C33A16 */
    uint8_t * layout_heading_tick_00C2[1];
    int16_t layout_heading_tick_00C6[12];
    uint8_t * layout_heading_tick_00DE[1];
    int16_t layout_heading_tick_00E2[1];
    uint8_t * layout_heading_tick_00E4[1];
    int16_t layout_heading_tick_00E8[1];
    uint8_t * layout_heading_tick_00EA[1];
    int16_t layout_heading_tick_00EE[2];
    uint8_t * layout_heading_tick_00F2[1];
    int16_t layout_heading_tick_00F6[12];
    uint8_t * layout_heading_tick_010E[1];
    int16_t layout_heading_tick_0112[1];
    uint8_t * layout_heading_tick_0114[1];
    int16_t layout_heading_tick_0118[1];
    uint8_t * layout_heading_tick_011A[1];
    int16_t layout_heading_tick_011E[4];
    uint8_t * layout_heading_tick_0126[1];
    int16_t layout_heading_tick_012A[2];
    uint8_t * layout_heading_tick_012E[1];
    int16_t layout_heading_tick_0132[1];
    uint8_t * layout_heading_tick_0134[1];
    int16_t layout_heading_tick_0138[8];
    uint8_t * layout_heading_tick_0148[1];
    int16_t layout_heading_tick_014C[7];
    uint8_t * layout_heading_tick_015A[1];
    int16_t layout_heading_tick_015E[2];
    uint8_t * layout_heading_tick_0162[1];
    int16_t layout_heading_tick_0166[4];
    uint8_t * layout_heading_tick_016E[1];
    int16_t layout_heading_tick_0172[3];
    uint8_t * layout_heading_tick_0178[1];
    int16_t layout_heading_tick_017C[2];
    uint8_t * layout_heading_tick_0180[1];
    int16_t layout_heading_tick_0184[6];
    uint8_t * layout_heading_tick_0190[1];
    int16_t layout_heading_tick_0194[1];
    uint8_t * layout_heading_tick_0196[1];
    int16_t layout_heading_tick_019A[10];
    uint8_t * layout_heading_tick_01AE[1];
    int16_t layout_heading_tick_01B2[2];
    uint8_t * layout_heading_tick_01B6[1];
    int16_t layout_heading_tick_01BA[4];
    uint8_t * layout_heading_tick_01C2[1];
    int16_t layout_heading_tick_01C6[2];
    uint8_t * layout_heading_tick_01CA[1];
    int16_t layout_heading_tick_01CE[1];
    uint8_t * layout_heading_tick_01D0[1];
    int16_t layout_heading_tick_01D4[2];
    uint8_t * layout_heading_tick_01D8[1];
    int16_t layout_heading_tick_01DC[2];
    uint8_t * layout_heading_tick_01E0[1];
    int16_t layout_heading_tick_01E4[3];
    uint8_t * layout_heading_tick_01EA[1];
    int16_t layout_heading_tick_01EE[2];
    uint8_t * layout_heading_tick_01F2[1];
    int16_t layout_heading_tick_01F6[4];
    uint8_t * layout_heading_tick_01FE[1];
    int16_t layout_heading_tick_0202[2];
    uint8_t * layout_heading_tick_0206[1];
    int16_t layout_heading_tick_020A[4];
    uint8_t * layout_heading_tick_0212[1];
    int16_t layout_heading_tick_0216[3];
    uint8_t * layout_heading_tick_021C[1];
    int16_t layout_heading_tick_0220[2];
    uint8_t * layout_heading_tick_0224[1];
    int16_t layout_heading_tick_0228[3];
    uint8_t * layout_heading_tick_022E[1];
    int16_t layout_heading_tick_0232[4];
    uint8_t * layout_heading_tick_023A[1];
    int16_t layout_heading_tick_023E[1];
    uint8_t * layout_heading_tick_0240[1];
    int16_t layout_heading_tick_0244[1];
    uint8_t * layout_heading_tick_0246[1];
    int16_t layout_heading_tick_024A[1];
    uint8_t * layout_heading_tick_024C[1];
    int16_t layout_heading_tick_0250[8];
    uint8_t * layout_heading_tick_0260[1];
    int16_t layout_heading_tick_0264[2];
    uint8_t * layout_heading_tick_0268[1];
    int16_t layout_heading_tick_026C[9];
    uint8_t * layout_heading_tick_027E[1];
    int16_t layout_heading_tick_0282[6];
    uint8_t * layout_heading_tick_028E[1];
    int16_t layout_heading_tick_0292[3];
    uint8_t * layout_heading_tick_0298[1];
    int16_t layout_heading_tick_029C[1];
    uint8_t * layout_heading_tick_029E[1];
    int16_t layout_heading_tick_02A2[1];
    uint8_t * layout_heading_tick_02A4[1];
    int16_t layout_heading_tick_02A8[1];
    uint8_t * layout_heading_tick_02AA[1];
    int16_t layout_heading_tick_02AE[1];
    uint8_t * layout_heading_tick_02B0[1];
    int16_t layout_heading_tick_02B4[5];
    uint8_t * layout_heading_tick_02BE[1];
    int16_t layout_heading_tick_02C2[1];
    uint8_t * layout_heading_tick_02C4[1];
    int16_t layout_heading_tick_02C8[2];
    uint8_t * layout_heading_tick_02CC[1];
    int16_t layout_heading_tick_02D0[10];
    uint8_t * layout_heading_tick_02E4[1];
    int16_t layout_heading_tick_02E8[28];
    uint8_t * layout_heading_tick_0320[1];
    int16_t layout_heading_tick_0324[2];
    uint8_t * layout_heading_tick_0328[1];
    int16_t layout_heading_tick_032C[38];
    uint8_t * layout_heading_tick_0378[1];
    int16_t layout_heading_tick_037C[2];
    uint8_t * layout_heading_tick_0380[1];
    int16_t layout_heading_tick_0384[2];
    uint8_t * layout_heading_tick_0388[1];
    int16_t layout_heading_tick_038C[2];
    uint8_t * layout_heading_tick_0390[1];
    int16_t layout_heading_tick_0394[7];
    uint8_t * layout_heading_tick_03A2[1];
    int16_t layout_heading_tick_03A6[3];
    uint8_t * layout_heading_tick_03AC[1];
    int16_t layout_heading_tick_03B0[2];
    uint8_t * layout_heading_tick_03B4[1];
    int16_t layout_heading_tick_03B8[2];
    uint8_t * layout_heading_tick_03BC[1];
    int16_t layout_heading_tick_03C0[1];
    uint8_t * layout_heading_tick_03C2[1];
    int16_t layout_heading_tick_03C6[9];
    uint8_t * layout_heading_tick_03D8[1];
    int16_t layout_heading_tick_03DC[20];
    uint8_t * layout_heading_tick_0404[1];
    int16_t layout_heading_tick_0408[18];
    uint8_t * layout_heading_tick_042C[1];
    int16_t layout_heading_tick_0430[3];
    uint8_t * layout_heading_tick_0436[1];
    int16_t layout_heading_tick_043A[15];
    uint8_t * layout_heading_tick_0458[1];
    int16_t layout_heading_tick_045C[3];
    uint8_t * layout_heading_tick_0462[1];
    int16_t layout_heading_tick_0466[3];
    uint8_t * layout_heading_tick_046C[1];
    int16_t layout_heading_tick_0470[2];
    uint8_t * layout_heading_tick_0474[1];
    int16_t layout_heading_tick_0478[10];
    uint8_t * layout_heading_tick_048C[1];
    int16_t layout_heading_tick_0490[2];
    uint8_t * layout_heading_tick_0494[1];
    int16_t layout_heading_tick_0498[4];
    uint8_t * layout_heading_tick_04A0[1];
    int16_t layout_heading_tick_04A4[4];
    uint8_t * layout_heading_tick_04AC[1];
    int16_t layout_heading_tick_04B0[2];
    uint8_t * layout_heading_tick_04B4[1];
    int16_t layout_heading_tick_04B8[2];
    uint8_t * layout_heading_tick_04BC[1];
    int16_t layout_heading_tick_04C0[4];
    uint8_t * layout_heading_tick_04C8[1];
    int16_t layout_heading_tick_04CC[3];
    uint8_t * layout_heading_tick_04D2[1];
    int16_t layout_heading_tick_04D6[2];
    uint8_t * layout_heading_tick_04DA[1];
    int16_t layout_heading_tick_04DE[10];
    uint8_t * layout_heading_tick_04F2[1];
    int16_t layout_heading_tick_04F6[10];
    uint8_t * layout_heading_tick_050A[1];
    int16_t layout_heading_tick_050E[3];
    uint8_t * layout_heading_tick_0514[1];
    int16_t layout_heading_tick_0518[3];
    uint8_t * layout_heading_tick_051E[1];
    int16_t layout_heading_tick_0522[2];
    uint8_t * layout_heading_tick_0526[1];
    int16_t layout_heading_tick_052A[3];
    uint8_t * layout_heading_tick_0530[1];
    int16_t layout_heading_tick_0534[2];
    uint8_t * layout_heading_tick_0538[1];
    int16_t layout_heading_tick_053C[10];
    uint8_t * layout_heading_tick_0550[1];
    int16_t layout_heading_tick_0554[11];
    uint8_t * layout_heading_tick_056A[1];
    int16_t layout_heading_tick_056E[11];
    uint8_t * layout_heading_tick_0584[1];
    int16_t layout_heading_tick_0588[7];
    uint8_t * layout_heading_tick_0596[1];
    int16_t layout_heading_tick_059A[3];
    uint8_t * layout_heading_tick_05A0[1];
    int16_t layout_heading_tick_05A4[12];
    uint8_t * layout_heading_tick_05BC[1];
    int16_t layout_heading_tick_05C0[2];
    uint8_t * layout_heading_tick_05C4[1];
    int16_t layout_heading_tick_05C8[20];
    uint8_t * layout_heading_tick_05F0[1];
    int16_t layout_heading_tick_05F4[4];
    uint8_t * layout_heading_tick_05FC[1];
    int16_t layout_heading_tick_0600[5];
    uint8_t * layout_heading_tick_060A[1];
    int16_t layout_heading_tick_060E[19];
    uint8_t * layout_heading_tick_0634[1];
    int16_t layout_heading_tick_0638[4];
    uint8_t * layout_heading_tick_0640[1];
    int16_t layout_heading_tick_0644[11];
    uint8_t * layout_heading_tick_065A[1];
    int16_t layout_heading_tick_065E[1];
    uint8_t * layout_heading_tick_0660[1];
    int16_t layout_heading_tick_0664[3];
    uint8_t * layout_heading_tick_066A[1];
    int16_t layout_heading_tick_066E[14];
    uint8_t * layout_heading_tick_068A[1];
    int16_t layout_heading_tick_068E[12];
    uint8_t * layout_heading_tick_06A6[1];
    int16_t layout_heading_tick_06AA[2];
    uint8_t * layout_heading_tick_06AE[1];
    int16_t layout_heading_tick_06B2[4];
    uint8_t * layout_heading_tick_06BA[1];
    int16_t layout_heading_tick_06BE[5];
    uint8_t * layout_heading_tick_06C8[1];
    int16_t layout_heading_tick_06CC[1];
    uint8_t * layout_heading_tick_06CE[1];
    int16_t layout_heading_tick_06D2[14];
    uint8_t * layout_heading_tick_06EE[1];
    int16_t layout_heading_tick_06F2[12];
    uint8_t * layout_heading_tick_070A[1];
    int16_t layout_heading_tick_070E[2];
    uint8_t * layout_heading_tick_0712[1];
    int16_t layout_heading_tick_0716[4];
    uint8_t * layout_heading_tick_071E[1];
    int16_t layout_heading_tick_0722[10];
    uint8_t * layout_heading_tick_0736[1];
    int16_t layout_heading_tick_073A[2];
    uint8_t * layout_heading_tick_073E[1];
    int16_t layout_heading_tick_0742[5];
    uint8_t * layout_heading_tick_074C[1];
    int16_t layout_heading_tick_0750[3];
    uint8_t * layout_heading_tick_0756[1];
    int16_t layout_heading_tick_075A[2];
    uint8_t * layout_heading_tick_075E[1];
    int16_t layout_heading_tick_0762[2];
    uint8_t * layout_heading_tick_0766[1];
    int16_t layout_heading_tick_076A[3];
    uint8_t * layout_heading_tick_0770[1];
    int16_t layout_heading_tick_0774[12];
    uint8_t * layout_heading_tick_078C[1];
    int16_t layout_heading_tick_0790[1];
    uint8_t * layout_heading_tick_0792[1];
    int16_t layout_heading_tick_0796[1];
    uint8_t * layout_heading_tick_0798[1];
    int16_t layout_heading_tick_079C[2];
    uint8_t * layout_heading_tick_07A0[1];
    int16_t layout_heading_tick_07A4[3];
    uint8_t * layout_heading_tick_07AA[1];
    int16_t layout_heading_tick_07AE[12];
    uint8_t * layout_heading_tick_07C6[1];
    int16_t layout_heading_tick_07CA[1];
    uint8_t * layout_heading_tick_07CC[1];
    int16_t layout_heading_tick_07D0[1];
    uint8_t * layout_heading_tick_07D2[1];
    int16_t layout_heading_tick_07D6[3];
    uint8_t * layout_heading_tick_07DC[1];
    int16_t layout_heading_tick_07E0[12];
    uint8_t * layout_heading_tick_07F8[1];
    int16_t layout_heading_tick_07FC[1];
    uint8_t * layout_heading_tick_07FE[1];
    int16_t layout_heading_tick_0802[1];
    uint8_t * layout_heading_tick_0804[1];
    int16_t layout_heading_tick_0808[1];
    uint8_t * layout_heading_tick_080A[1];
    int16_t layout_heading_tick_080E[1];
    uint8_t * layout_heading_tick_0810[1];
    int16_t layout_heading_tick_0814[13];
    uint8_t * layout_heading_tick_082E[1];
    int16_t layout_heading_tick_0832[1];
    uint8_t * layout_heading_tick_0834[1];
    int16_t layout_heading_tick_0838[1];
    uint8_t * layout_heading_tick_083A[1];
    int16_t layout_heading_tick_083E[3];
    uint8_t * layout_heading_tick_0844[1];
    int16_t layout_heading_tick_0848[1];
    uint8_t * layout_heading_tick_084A[1];
    int16_t layout_heading_tick_084E[1];
    uint8_t * layout_heading_tick_0850[1];
    int16_t layout_heading_tick_0854[1];
    uint8_t * layout_heading_tick_0856[1];
    int16_t layout_heading_tick_085A[3];
    uint8_t * layout_heading_tick_0860[1];
    int16_t layout_heading_tick_0864[8];
    uint8_t * layout_heading_tick_0874[1];
    int16_t layout_heading_tick_0878[5];
    uint8_t * layout_heading_tick_0882[1];
    int16_t layout_heading_tick_0886[8];
    uint8_t * layout_heading_tick_0896[1];
    int16_t layout_heading_tick_089A[1];
    uint8_t * layout_heading_tick_089C[1];
    int16_t layout_heading_tick_08A0[1];
    uint8_t * layout_heading_tick_08A2[1];
    int16_t layout_heading_tick_08A6[1];
    uint8_t * layout_heading_tick_08A8[1];
    int16_t layout_heading_tick_08AC[2];
    uint8_t * layout_heading_tick_08B0[1];
    int16_t layout_heading_tick_08B4[4];
    uint8_t * layout_heading_tick_08BC[1];
    int16_t layout_heading_tick_08C0[2];
    uint8_t * layout_heading_tick_08C4[1];
    int16_t layout_heading_tick_08C8[2];
    uint8_t * layout_heading_tick_08CC[1];
    int16_t layout_heading_tick_08D0[1];
    uint8_t * layout_heading_tick_08D2[1];
    int16_t layout_heading_tick_08D6[4];
    uint8_t * layout_heading_tick_08DE[1];
    int16_t layout_heading_tick_08E2[2];
    uint8_t * layout_heading_tick_08E6[1];
    int16_t layout_heading_tick_08EA[1];
    uint8_t * layout_heading_tick_08EC[1];
    int16_t layout_heading_tick_08F0[20];
    uint8_t * layout_heading_tick_0918[1];
    int16_t layout_heading_tick_091C[108];
    uint8_t * layout_heading_tick_09F4[1];
    int16_t layout_heading_tick_09F8[1];
    uint8_t * layout_heading_tick_09FA[1];
    int16_t layout_heading_tick_09FE[1];
    uint8_t * layout_heading_tick_0A00[1];
    int16_t layout_heading_tick_0A04[2];
    uint8_t * layout_heading_tick_0A08[1];
    int16_t layout_heading_tick_0A0C[3];
    uint8_t * layout_heading_tick_0A12[1];
    int16_t layout_heading_tick_0A16[5];
    uint8_t * layout_heading_tick_0A20[1];
    int16_t layout_heading_tick_0A24[1];
    uint8_t * layout_heading_tick_0A26[1];
    int16_t layout_heading_tick_0A2A[7];
    uint8_t * layout_heading_tick_0A38[1];
    int16_t layout_heading_tick_0A3C[1];
    uint8_t * layout_heading_tick_0A3E[1];
    int16_t layout_heading_tick_0A42[22];
    uint8_t * layout_heading_tick_0A6E[1];
    int16_t layout_heading_tick_0A72[1];
    uint8_t * layout_heading_tick_0A74[1];
    int16_t layout_heading_tick_0A78[1];
    uint8_t * layout_heading_tick_0A7A[1];
    int16_t layout_heading_tick_0A7E[2];
    uint8_t * layout_heading_tick_0A82[1];
    int16_t layout_heading_tick_0A86[14];
    uint8_t * layout_heading_tick_0AA2[1];
    int16_t layout_heading_tick_0AA6[2];
    uint8_t * layout_heading_tick_0AAA[1];
    int16_t layout_heading_tick_0AAE[12];
    uint8_t * layout_heading_tick_0AC6[1];
    int16_t layout_heading_tick_0ACA[1];
    uint8_t * layout_heading_tick_0ACC[1];
    int16_t layout_heading_tick_0AD0[12];
    uint8_t * layout_heading_tick_0AE8[1];
    int16_t layout_heading_tick_0AEC[1];
    uint8_t * layout_heading_tick_0AEE[1];
    int16_t layout_heading_tick_0AF2[7];
    uint8_t * layout_heading_tick_0B00[1];
    int16_t layout_heading_tick_0B04[1];
    uint8_t * layout_heading_tick_0B06[1];
    int16_t layout_heading_tick_0B0A[2];
    uint8_t * layout_heading_tick_0B0E[1];
    int16_t layout_heading_tick_0B12[3];
    uint8_t * layout_heading_tick_0B18[2];
    int16_t layout_heading_tick_0B20[2];
    uint8_t * layout_heading_tick_0B24[1];
    int16_t layout_heading_tick_0B28[1];
    OffsetPair jitter_steps[8]; /* $C34540: the target box's jitter offsets */
    int16_t hud_frame_points[6][2]; /* $C34560: six (x, y) points; the frame is the box through points 0 and 4 */
    uint16_t hud_frame_colours[10]; /* $C34578 */
    OffsetPair box_corners[5]; /* $C3458C: the target box's corners, a closed square of (x, y) offsets around the mark */
    uint8_t unknown_C345A0[940]; /* code, up to the range ring */
    uint8_t range_ring[42]; /* $C3494C */
    uint8_t range_point[90]; /* $C34976 */
    uint8_t symbol_small[26]; /* $C349D0 */
    uint8_t symbol_large[102]; /* $C349EA */
    ModelData model_data; /* $C34A50: the models */
    MessageEntry message_table[54]; /* $C3D0A0 */
    uint8_t unknown_C3D688[8]; /* $C3D688 */
    int16_t matrix_side_zero_targets[62]; /* $C3D690: word table up to the alternate table, indexed by the control lane */
    union GAME_PACKED { int16_t matrix_side_alt_targets_w[66]; uint8_t matrix_side_alt_targets[132]; }; /* +D70C */
    int16_t small_glyphs[64]; /* $C3D790: glyph offsets from the table start */
    uint8_t small_glyph_rows[236]; /* $C3D810: five rows of one byte per glyph */
    int16_t large_glyphs[64]; /* $C3D8FC: glyph offsets from the table start */
    uint8_t large_glyph_rows[388]; /* $C3D97C: seven rows of one byte per glyph */
    int16_t arctan_table[329]; /* +DB00: word[257]: atan(i / 256) in tenths of a degree; the lookup can read the 72 words after it */
    int16_t matrix_angle_table_fine[259]; /* $C3DD92 */
    union GAME_PACKED { int16_t matrix_angle_table_mid_w[552]; uint8_t matrix_angle_table_mid[1104]; }; /* $C3DF98 */
    union GAME_PACKED { int16_t matrix_angle_table_coarse_w[255]; uint8_t matrix_angle_table_coarse[510]; }; /* $C3E3E8 */
    uint8_t matrix_angle_table_coarse_01FE[2];
    int16_t sine_table[908]; /* $C3E5E8 */
    uint8_t menu_available_codes[10]; /* $C3ED00 */
    union GAME_PACKED { int16_t message_directory_w[110]; uint8_t message_directory[220]; }; /* +ED0A */
    int16_t menu_selector_directory[37]; /* +EDE6: signed relative words in C24FA4 */
    uint8_t menu_selector_texts[420]; /* +EE30: the selector records and their strings (bytes) */
    uint8_t unknown_C3EFD4[1];
    uint8_t challenge_text[536]; /* +EFD5 */
    union GAME_PACKED { int16_t challenge_text_218_w[437]; uint8_t challenge_text_218[875]; }; /* $C3F1ED */
    uint8_t at_C3F558[43]; /* $C3F558 */
    uint8_t at_C3F583[86]; /* $C3F583 */
    uint8_t at_C3F5D9[40]; /* $C3F5D9 */
    uint8_t at_C3F601[40]; /* $C3F601 */
    uint8_t at_C3F629[44]; /* $C3F629 */
    uint8_t at_C3F655[42]; /* $C3F655 */
    uint8_t at_C3F67F[30]; /* $C3F67F */
    union GAME_PACKED { int16_t at_C3F69D_w[892]; uint8_t at_C3F69D[1785]; }; /* $C3F69D */
    uint8_t date_text[24]; /* $C3FD96: the date line; the month name is written reversed at +12..+20, the day at +21 */
    uint8_t unknown_C3FDAE[594];
    /* $C40000 */
    union GAME_PACKED { uint8_t unknown_C40000[3710]; int16_t unknown_C40000_w[1855]; }; /* the end of the message strings: bytes first */
    uint8_t unknown_C40000_0E7E[1];
    uint8_t at_C40E7F[487]; /* +E7F */
    union GAME_PACKED { int16_t message_positions_w[101]; uint8_t message_positions[202]; }; /* +1066 */
    int8_t depth_table[64]; /* $C41130 */
    uint8_t selector_map[16]; /* $C41170 */
    RowHelperRow row_helpers[4]; /* $C41180 */
    uint8_t cursor_map[16]; /* $C411A0 */
    GroupHelperRow group_helpers[4]; /* $C411B0 */
    struct GAME_PACKED {
        TranslateRow row[3];
        uint8_t last_row[22]; /* the fourth row is cut short by root_route */
    } control_translate; /* $C411F0 */
    /* Each root table is a directory of word offsets (the first offset is the directory's own size) followed by the
     * byte streams of band types, skip counts and cell selectors those offsets reach. */
    struct GAME_PACKED { uint16_t offsets[4]; uint8_t streams[602]; } root_route; /* $C4124E */
    struct GAME_PACKED { uint16_t offsets[32]; uint8_t streams[2978]; } root_normal; /* $C414B0 */
    struct GAME_PACKED { uint16_t offsets[64]; uint8_t streams[382]; } root_derived; /* $C42092 */
    uint8_t unknown_C42290[1906]; /* the template directories, now typed data in src/data/template_cells.c */
    int16_t scene_pose_table[41]; /* $C42A02 */
    union GAME_PACKED { int16_t context_position_presets_w[33]; uint8_t context_position_presets[66]; }; /* $C42A54 */
    union GAME_PACKED { int16_t at_C42A96_w[265]; uint8_t at_C42A96[530]; }; /* $C42A96 */
    uint8_t at_C42A96_0212[452];
    uint8_t fa18_map_packet_packet_runtime_base_1c4[5780]; /* +2E6C: the map packet payload: bytes, parsed big-endian by world/map_packet_*.c */
    ModelDataC model_data_c; /* +4500: models among the variables */
    uint8_t at_C45624[52]; /* +5624 */
    uint32_t var_C45658; /* +5658 */
    int32_t fixed_altitude; /* +565C: long: the altitude shown while FIXED_READOUTS is set */
    uint8_t *long_table; /* +5660: long: address of a 16-long table */
    uint32_t context_map_middle_cache; /* +5664 */
    uint32_t master_volume_target; /* +5668: long: level the master volume fades toward ($C24FE8) */
    uint16_t draw_page; /* +566C: word: nonzero when page 1 is the draw page */
    union GAME_PACKED {
        struct GAME_PACKED {
            uint32_t page0_plane_table; /* +566E: long[4] per page, page 1 follows */
            uint8_t unknown_C45672[28];
    uint8_t at_C4568E[40]; /* +568E */
        };
        struct GAME_PACKED {
            uint8_t *plane_table[2][4]; /* +566E: the four plane pointers of each page */
            uint32_t pointer_table[2][5]; /* +568E: each page's five-entry table ($C2F558) */
        };
    };
    const PlaneTable *page_plane_table; /* +56B6: long: address of the draw page's plane-pointer table */
    uint8_t *page_pointer_table; /* +56BA: long: address of the draw page's second table ($C2F558) */
    uint8_t *render_buffers_a[5]; /* +56BE: long[5]: work buffers, the fifth optional */
    uint8_t *render_buffers_b[5]; /* +56D2: long[5]: work buffers */
    union GAME_PACKED {
        uint32_t line_style; /* +56E6: long: $C456E6-$C456E9 (planes, colour) */
        struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

            union GAME_PACKED {
                uint16_t line_colour; /* +56E8: word: line colour in the low byte; negative: CURRENT_COLOUR */
                struct GAME_PACKED {
                    uint8_t unknown_C456E8[1];
                    uint8_t line_colour_01;
                } s56E8;
            } u56E8;
            union GAME_PACKED {
                uint16_t line_style_word; /* +56E6: long: $C456E6-$C456E9 (planes, colour) */
                struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

                    uint8_t line_planes;
                    uint8_t unknown_C456E6[1];
#else

                    uint8_t unknown_C456E6[1];
                    uint8_t line_planes;
#endif
 /* +56E7: byte: planes a line is drawn into (bit n: table entry 3-n) */
                } s56E6;
            } u56E6;
#else

            union GAME_PACKED {
                uint16_t line_style_word; /* +56E6: long: $C456E6-$C456E9 (planes, colour) */
                struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

                    uint8_t line_planes;
                    uint8_t unknown_C456E6[1];
#else

                    uint8_t unknown_C456E6[1];
                    uint8_t line_planes;
#endif
 /* +56E7: byte: planes a line is drawn into (bit n: table entry 3-n) */
                } s56E6;
            } u56E6;
            union GAME_PACKED {
                uint16_t line_colour; /* +56E8: word: line colour in the low byte; negative: CURRENT_COLOUR */
                struct GAME_PACKED {
                    uint8_t unknown_C456E8[1];
                    uint8_t line_colour_01;
                } s56E8;
            } u56E8;
#endif

        } s56E6;
    } u56E6; /* +56E6 */
    union GAME_PACKED {
        uint32_t poly_complement; /* +56EA: word: bit n complements plane entry 3 - n (with LINE_COLOUR) */
        struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

            uint16_t poly_mask_blit;
            union GAME_PACKED {
                uint16_t poly_complement_word; /* +56EA: word: bit n complements plane entry 3 - n (with LINE_COLOUR) */
                struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

                    uint8_t point_xor_planes;
                    uint8_t unknown_C456EA[1];
#else

                    uint8_t unknown_C456EA[1];
                    uint8_t point_xor_planes;
#endif
 /* +56EB: byte: planes toggled instead of drawn (LINE_COLOUR >= 0) */
                } s56EA;
            } u56EA;
#else

            union GAME_PACKED {
                uint16_t poly_complement_word; /* +56EA: word: bit n complements plane entry 3 - n (with LINE_COLOUR) */
                struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

                    uint8_t point_xor_planes;
                    uint8_t unknown_C456EA[1];
#else

                    uint8_t unknown_C456EA[1];
                    uint8_t point_xor_planes;
#endif
 /* +56EB: byte: planes toggled instead of drawn (LINE_COLOUR >= 0) */
                } s56EA;
            } u56EA;
            uint16_t poly_mask_blit;
#endif
 /* +56EC: word: nonzero: blit the mask between planes instead */
        } s56EA;
    } u56EA; /* +56EA */
    int32_t work_x; /* +56EE */
    uint16_t work_y; /* +56F2 */
    uint8_t unknown_C456F4[2];
    int32_t work_z; /* +56F6 */
    uint32_t reference_18; /* +56FA: long: compared with record field +$18 */
    uint8_t message_live_cursor[4]; /* +56FE */
    uint32_t message_live_cursor_04; /* +5702 */
    uint32_t message_live_cursor_08; /* +5706 */
    union GAME_PACKED { uint32_t message_restart_cursor_l[3]; uint8_t message_restart_cursor[12]; }; /* +570A */
    Point3L postflight_vector_current; /* merged */
    Point3L postflight_vector_previous; /* merged */
    uint8_t unknown_C4572E[12];
    uint8_t *post_input_record_list; /* +573A: long: signed-word-terminated 10-byte entries scanned by $C25070 */
    uint32_t message_timer; /* +573E: long */
    uint8_t unknown_C45742[2];
    uint16_t message_delay; /* +5744 */
    union GAME_PACKED { int16_t message_wait_w[1]; uint8_t message_wait[2]; }; /* +5746 */
    union GAME_PACKED { int16_t message_repeat_w[1]; uint8_t message_repeat[2]; }; /* +5748 */
    union GAME_PACKED {
        uint32_t message_queue; /* +574A: words: queued message codes */
        struct GAME_PACKED {
            uint16_t message_queue_word; /* +574A: words: queued message codes */
            uint16_t message_queue_02;


        } s574A;
        uint16_t words[21]; /* the whole queue, +574A..+5773: message codes, 0 ends it */
    } u574A; /* +574A */
    uint16_t input_ticks[3]; /* +5774 */
    uint8_t unknown_C4577A[2];
    uint16_t control_accumulator_companion; /* +577C: word: cleared by $C1B602 */
    uint16_t input_state_word; /* +577E */
    uint16_t input_state_mirror; /* +5780 */
    int16_t scene_dispatch_gate; /* +5782: word: cleared at scene dispatch entry ($C28734) */
    uint8_t record_updates_on; /* +5784: byte */
    uint8_t context_select; /* +5785: byte: dispatcher context (memory map) */
    uint8_t attitude_latch; /* +5786: byte: set while angle A is in (60, 315) degrees */
    uint8_t command_mode_gate; /* +5787 */
    uint8_t context_aux; /* +5788: byte */
    uint8_t record_action_inactive; /* +5789: byte tested by the record-action dispatcher (C23xxx) */
    uint8_t record_view_flag; /* +578A: byte: selected viewer +$16 bit 2 at $C24150 */
    uint8_t unknown_C4578B[1];
    uint8_t menu_context_flag; /* +578C: byte tested by C10DAE's bit-nine route */
    uint8_t unknown_C4578D[1];
    uint8_t menu_context_flag_02; /* +578E */
    uint8_t menu_context_flag_03; /* +578F */
    uint8_t schedule_blocked; /* +5790: byte: active recorder blocks dispatch */
    uint8_t command_enable_gate; /* +5791 */
    uint8_t menu_table_action; /* +5792: byte consumed by C0FE36: 1 load, 2 clear */
    uint8_t text_always; /* +5793: byte: draw text even while a context runs */
    uint8_t unknown_C45794[1];
    uint8_t post_input_aux; /* +5795: byte */
    uint8_t mode_messages_off; /* +5796: byte: skips the mode messages once (cleared after) */
    uint8_t fire_alert_countdown; /* +5797: byte: set to 8 for the viewed selected-fire record ($C237E8) */
    uint8_t player_phase; /* +5798: byte: set to 4 when nonzero */
    uint8_t player_phase_01; /* +5799 */
    uint8_t command_status_byte; /* +579A: byte: sign tested by $C0833E */
    uint8_t unknown_C4579B[1];
    uint8_t command_status_byte_02; /* +579C */
    uint8_t command_status_byte_03; /* +579D */
    uint8_t command_status_byte_04; /* +579E */
    uint8_t command_status_byte_05; /* +579F */
    uint8_t scene_root_ready; /* +57A0: byte: cleared as the scene root is placed ($C092A0) */
    uint8_t post_input_expired; /* +57A1: byte: set once POST_INPUT_COUNTDOWN runs out */
    uint8_t keep_line_style; /* +57A2: byte: thin polygons keep the line style */
    uint8_t key_taken; /* +57A3: byte: a key was queued this update */
    uint8_t fixed_readouts; /* +57A4: byte: nonzero holds the position readouts and shows FIXED_ALTITUDE */
    uint8_t sort_lists_on; /* +57A5: byte: sort the lists at SORT_LISTS */
    uint8_t track_started; /* +57A6: byte: set once tracking has snapped to a direction */
    uint8_t view_mode; /* +57A7: byte: selects LINE_LAST_ROW */
    uint8_t view_mode_auxiliary; /* +57A8 */
    uint8_t view_mode_companion; /* +57A9 */
    uint8_t unknown_C457AA[1];
    uint8_t bar_e_flag; /* +57AB: byte */
    uint8_t target_enabled; /* +57AC: byte: compute TARGET_POINT */
    uint8_t pause_a; /* +57AD: byte: nonzero blocks panning */
    uint8_t post_input_event; /* +57AE: byte: event flag cleared on completion */
    uint8_t post_input_event_01; /* +57AF */
    uint8_t update_map_override; /* +57B0 */
    int8_t matrix_route_selector; /* +57B1: signed byte selector for the default route */
    uint8_t update_tail_condition; /* +57B2 */
    uint8_t update_tail_condition_01; /* +57B3 */
    uint8_t context_started; /* +57B4: byte */
    uint8_t context_smooth; /* +57B5: byte: nonzero turns a context view gradually */
    uint8_t origin_adjustment_mode; /* +57B6 */
    uint8_t fire_record_pending; /* +57B7: byte: set by selected-fire record initializer ($C23752) */
    uint8_t fire_record_pending_01; /* +57B8 */
    uint8_t command_next_target_flag; /* +57B9 */
    uint8_t space_command_latch; /* +57BA: byte: set by $C0833E */
    uint8_t space_command_latch_01; /* +57BB */
    uint8_t pair_override; /* +57BC: byte: one-shot "ready" override, consumed */
    uint8_t pair_override_01; /* +57BD */
    uint8_t schedule_saved_view; /* +57BE: byte: saved VIEW_SIDE, bit 7 marks it taken */
    uint8_t unknown_C457BF[1];
    uint8_t redraw_keep_state; /* +57C0: byte: nonzero keeps the two values below */
    uint8_t tick_clock; /* +57C1 */
    uint8_t unknown_C457C2[1];
    uint8_t message_state_b; /* +57C3: byte */
    uint8_t unknown_C457C4[1];
    uint8_t mode_table_changed; /* +57C5: byte: mode-table counter changed ($C23832/$C23852) */
    uint8_t message_state_a; /* +57C6: byte */
    uint8_t challenge[4]; /* +57C7 */
    uint8_t expected_code; /* +57CB: byte[]: the code to type; a byte <= 0 ends it */
    uint8_t unknown_C457CC[7];
    uint8_t command_return_state; /* +57D3 */
    uint8_t command_return_state_01; /* +57D4 */
    uint8_t command_event_counter; /* +57D5 */
    uint8_t fifth_buffer_used; /* +57D6: byte: clear the fifth A buffer too */
    uint8_t volume_fading; /* +57D7: byte: nonzero while the master volume fades */
    uint8_t player_ready; /* +57D8: byte: set to 1 */
    uint8_t context_readouts; /* +57D9: byte: with COCKPIT_FLAGS bit 6, readouts are drawn in a context */
    uint8_t unknown_C457DA[1];
    uint8_t message_pace[1]; /* +57DB */
    uint8_t message_flags; /* +57DC */
    uint8_t zoom_flags; /* +57DD: byte: bit 7 = zoom at $80 */
    uint8_t message_ready; /* +57DE */
    uint8_t message_segment_delay[1]; /* +57DF */
    uint8_t message_state_c; /* +57E0: byte */
    uint8_t key_raw[10]; /* +57E1: byte[10]: raw key codes */
    uint8_t key_translated[10]; /* +57EB: byte[]: translated keys */
    uint8_t message_buffer_space; /* +57F5 */
    uint8_t key_translated_write; /* +57F6: byte: KEY_TRANSLATED slot */
    uint8_t key_write; /* +57F7: byte: next KEY_RAW slot */
    uint8_t message_event_cursor; /* +57F8 */
    uint8_t key_count; /* +57F9: byte: keys queued */
    uint8_t text_line[1]; /* $C457FA */
    uint8_t at_C457FB[15]; /* $C457FB */
    uint8_t message_line[32]; /* +580A: 26 characters: the message line as drawn */
    uint8_t sequence_phase; /* +582A: byte: $FF, 1, 2 or 3 */
    uint8_t sequence_flag; /* +582B: byte */
    int8_t sequence_step; /* +582C: byte: set to 4 with phase 3 */
    uint8_t external_input_latch; /* +582D */
    uint8_t stick_y; /* +582E: byte: joystick up $10, down $20 (pans the view) */
    uint8_t command_trim_input; /* +582F */
    uint8_t stick_x; /* +5830: byte: joystick left $08, right $04 (rotates the view) */
    uint8_t stick_y_held; /* +5831: byte: an up/down direction is latched */
    uint8_t stick_x_held; /* +5832: byte: a left/right direction is latched */
    uint8_t context_publish_return_mode; /* +5833: byte: copied to CONTEXT_SELECT by C1BF1E */
    uint8_t at_C45834[1]; /* +5834 */
    uint8_t menu_context_saved_select_01; /* +5835 */
    uint8_t redraw_first; /* +5836 */
    int8_t gauge_refresh; /* +5837: byte: positive redraws the gauge bar */
    uint8_t postflight_prefix_gate; /* +5838 */
    uint8_t grid_z_redraws; /* +5839: byte: passes left to redraw the grid row readout */
    uint8_t grid_x_redraws; /* +583A: byte: passes left to redraw the grid column readout */
    uint8_t scale_redraws; /* +583B: byte: passes left to redraw the scale readout */
    uint8_t info_redraws; /* +583C: byte: passes left to redraw the message line */
    uint8_t display_update; /* +583D: byte: display update request */
    uint8_t bar_redraws_a; /* +583E: byte: passes left to redraw the $C30B5C marker line */
    uint8_t bar_redraws_b; /* +583F: byte: ... its first bar (record word 0 bit 11) */
    uint8_t bar_redraws_c; /* +5840: byte: ... its second bar (PLAYER_FLAGS_G) */
    uint8_t unknown_C45841[1];
    uint8_t bar_redraws_e; /* +5842: byte: ... its third bar, flashing with BAR_E_FLAG */
    uint8_t stores_redraws; /* +5843: byte: stores mark draw count ($C30A00) */
    uint8_t weapon_redraws; /* +5844: byte: passes left to redraw the weapon status */
    uint8_t bar_redraws_d; /* +5845: byte: passes left to redraw the $C30D34 image */
    uint8_t bar_redraws_f; /* +5846: byte: positive sets the $C30D34 bar (with DISPLAY_FORCE bit 1) */
    uint8_t script_count; /* +5847: byte: bit 7 is a flag; bits 0-6 a repeat count */
    uint8_t scene_pose_entry; /* +5848: byte: which SCENE_POSE_TABLE entry the root takes */
    uint8_t postflight_failure_input; /* +5849: byte: $10 selects queue code $62 ($C118A0) */
    uint8_t unknown_C4584A[1];
    uint8_t recorder_mode; /* +584B: byte: 0 records, 1 plays back, 4 full */
    uint8_t mission_level_a; /* +584C: byte: reset to $10 */
    uint8_t mission_level_b; /* +584D: byte: reset to $10 */
    uint8_t command_chaff_timer; /* +584E */
    uint8_t command_flare_timer; /* +584F */
    int8_t condition_byte_a; /* +5850: byte: matched against the first byte list */
    uint8_t selector_b; /* +5851 */
    uint8_t unknown_C45852[2];
    uint8_t view_octant; /* +5854: byte: 0-7, 45-degree sector of the view angle */
    uint8_t view_octant_01; /* +5855 */
    uint8_t derived_root; /* +5856 */
    uint8_t menu_transition_flag; /* +5857: byte set/cleared by alternate menu callbacks */
    uint8_t update_mask; /* +5858: byte: bits $0B set when the latch changes */
    uint8_t refresh_prepared; /* +5859 */
    uint8_t item_flags; /* +585A */
    uint8_t header_byte; /* +585B */
    uint8_t sort_list_count; /* +585C: byte: lists to sort */
    uint8_t sort_list_next; /* +585D: byte: the next list, counting down */
    uint8_t emitted_count; /* +585E */
    uint8_t reverse_count; /* +585F */
    uint8_t message_kind; /* +5860: byte: kind bits last shown */
    uint8_t message_redraws; /* +5861: byte: redraw passes for a new kind */
    uint8_t message_flags_5862; /* +5862: byte: the loaded entry's flags; its kind bits after each update */
    uint8_t message_sound; /* +5863: byte: the loaded entry's sound byte */
    uint8_t cell_checks; /* +5864: byte: nonzero enables the cell check */
    uint8_t refresh_alternate; /* +5865 */
    uint8_t retain_context; /* +5866 */
    uint8_t retain_context_01; /* +5867 */
    uint8_t selection_active; /* +5868: byte: cleared with the selection */
    uint8_t selection_active_01; /* +5869 */
    uint8_t selection_active_02; /* +586A */
    uint8_t attitude_band; /* +586B: byte: 0-3 by how far angle A is from level */
    uint8_t attitude_near; /* +586C: byte: 1 while angle A is in (45, 320) degrees */
    uint8_t postflight_prefix_bits; /* +586D */
    uint8_t threat_events; /* +586E: byte: bit 1 friendly near, 2 enemy near, 3 cruise, 4 IR, 5 radar missile */
    uint8_t player_flags_f; /* +586F */
    uint8_t function_key_level; /* +5870: byte: F1-F9 $0C..$6C, F10 $79 */
    uint8_t message_state_d; /* +5871: byte */
    uint8_t unknown_C45872[6];
    uint8_t key_state; /* +5878: byte[3]: cleared after a key */
    uint8_t key_state_01; /* +5879 */
    uint8_t key_state_02; /* +587A */
    uint8_t unknown_C4587B[8];
    uint8_t postflight_prefix_tick; /* +5883 */
    uint8_t zoom_readout_flags; /* +5884: byte: bit 0 clears the zoom readout instead */
    uint8_t command_gear_message; /* +5885 */
    uint8_t info_request; /* +5886: byte: negative asks for the next info page, bit 0 the same page */
    uint8_t info_delay; /* +5887: byte: passes before the target info takes the line */
    uint8_t magnitude_alert_latch; /* +5888: byte: set while the magnitude alert has fired */
    uint8_t player_flags_e; /* +5889 */
    uint8_t tone_mute; /* +588A: byte: > 0 suppresses tones ($C3316A) */
    uint8_t mission_flags_a; /* +588B */
    uint8_t mission_flags_b[1]; /* $C4588C */
    uint8_t at_C4588D[10]; /* $C4588D */
    uint8_t postflight_reset_remaining; /* +5897: byte: decremented by $C11788; positive value repeats at $C11830 */
    uint8_t attempts_left; /* +5898: byte: decremented by the outcome stage; negative ends it */
    uint8_t player_flags_a; /* +5899 */
    uint8_t player_flags_b; /* +589A */
    uint8_t condition_met_a; /* +589B: byte: 1 when CONDITIONS_A matches */
    uint8_t condition_met_b; /* +589C: byte */
    uint8_t condition_met_b_01; /* +589D */
    uint8_t display_selection_flag; /* +589E */
    uint8_t display_selection_flag_01; /* +589F */
    uint8_t viewport_mode; /* +58A0: byte: current viewport mode */
    uint8_t viewport_target; /* +58A1: byte: mode being changed to */
    uint8_t unknown_C458A2[1];
    uint8_t viewport_countdown; /* +58A3: byte: passes before the viewport palette steps */
    uint8_t table_clear_mode; /* +58A4: byte: set to 2 by clear_long_table */
    uint8_t origin_detail_counter; /* +58A5 */
    uint8_t mode_select; /* +58A6: byte: $7E/$7F have no table entry */
    uint8_t scene_dispatch_limit; /* +58A7: byte: maximum low-seven-bit stream selector ($C287A6) */
    uint8_t scene_dispatch_limit_previous; /* +58A8: byte: saved before scene initialization ($C0FAA4) */
    uint8_t scene_dispatch_created; /* +58A9: signed byte: incremented for created class-$10 records ($C28C4A) */
    uint8_t scene_dispatch_admitted; /* +58AA: signed byte: must exceed SCENE_DISPATCH_CREATED ($C28BC2) */
    uint8_t scene_dispatch_aux; /* +58AB: byte: non-transient enemy aircraft expiries (C25B66); reset at C2872E, compared with mission qu... */
    uint8_t context_request; /* +58AC: byte: a context run was asked for (negative: cancelled) */
    uint8_t context_gate; /* +58AD: byte */
    uint8_t context_state; /* +58AE: byte */
    uint8_t origin_auxiliary_flag; /* +58AF */
    uint8_t fire_state; /* +58B0: byte */
    uint8_t player_flags_d; /* +58B1 */
    uint8_t view_side; /* +58B2: byte: or'ed into the tracked view identity */
    uint8_t player_flags_c; /* +58B3 */
    uint8_t shoot_cue; /* +58B4: byte: 1 target in reach, 2 in reach and closing fast; the cue shows while set */
    uint8_t player_flags_g; /* +58B5 */
    uint8_t unknown_C458B6[5];
    uint8_t position_valid; /* +58BB: byte: set to 1 */
    uint8_t record_rate; /* +58BC: byte: 5, 3 or 1 from classify_record_rate ($C1C7F6) */
    uint8_t visit_clock; /* +58BD */
    uint8_t visit_clock_01; /* +58BE */
    uint8_t unknown_C458BF[1];
    uint16_t phase_word; /* +58C0: word: cleared with phase 3 */
    uint16_t mission_counter; /* +58C2: word */
    int16_t compass_tape; /* +58C4: word: compass tape position, 0-95 */
    uint16_t command_word; /* +58C6: word: bit 3 cleared by $C08394 */
    uint16_t crash_flags; /* +58C8: word: bit 15 crash imminent */
    uint16_t status_ca; /* +58CA: word: bit 1 = exactly one angle past 90 degrees */
    union GAME_PACKED {
        uint16_t cockpit_flags; /* +58CC: word: bit 0 posted message held, 2 keep message, 7 threat message, 10 slide animation started */
        struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

 /* +58CC: word: bit 0 posted message held, 2 keep message, 7 threat message, 10 slide animation started */
            uint8_t schedule_status;
            uint8_t cockpit_flags_byte;
#else

            uint8_t cockpit_flags_byte; /* +58CC: word: bit 0 posted message held, 2 keep message, 7 threat message, 10 slide animation started */
            uint8_t schedule_status;
#endif
 /* +58CD: byte: bit 6 enables C09E06 mode dispatch */
        } s58CC;
    } u58CC; /* +58CC */
    uint16_t message_state; /* +58CE: word: bit 13 timing started, bit 5 flash in its second phase */
    uint16_t render_flags_58D0; /* +58D0: word: bit 4 set while the matrix side metric is below its limit */
    uint16_t update_display_flags; /* +58D2 */
    uint8_t at_C458D4[2]; /* +58D4 */
    uint16_t posted_flags; /* +58D6: word: bit 5 a message was posted with its own time */
    int16_t redraw_state_word; /* +58D8: word */
    union GAME_PACKED {
        uint16_t stream_skip; /* +58DA: word: low 4 bits = 52-byte records to skip */
        struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

            uint8_t display_force;
            uint8_t unknown_C458DA[1];
#else

            uint8_t unknown_C458DA[1];
            uint8_t display_force;
#endif
 /* +58DB: byte: bit 0 forces display updates */
        } s58DA;
    } u58DA; /* +58DA */
    uint16_t target_record; /* +58DC: word: index of the targeted record, 0 = none */
    int16_t view_record; /* +58DE: word: offset of the viewed control record */
    uint16_t readout_maximum; /* +58E0: word */
    uint8_t unknown_C458E2[10];
    uint16_t clip_errors; /* +58EC: word: polygons dropped for a degenerate closing edge */
    uint8_t unknown_C458EE[2];
    uint16_t matrix_side_response; /* +58F0: word: $C1342C changes negative to 2 */
    uint8_t unknown_C458F2[4];
    uint16_t gauge_source; /* +58F6: word: bits 10-14 are the gauge bar's level */
    uint16_t speed_shown; /* +58F8: word: the speed readout's cache (bit 15 drawn) */
    uint8_t unknown_C458FA[2];
    uint16_t byte_2b_shown; /* +58FC: word: the record +$2B readout's cache */
    uint8_t unknown_C458FE[2];
    uint32_t altitude_shown; /* +5900: long: the altitude readout's cache (bit 31 drawn) */
    uint32_t menu_time_pending; /* +5904: long: saved sample, then elapsed delta in C11A50 */
    uint32_t menu_time_total; /* +5908: long: accumulated by C11A50 */
    uint32_t menu_time_optional; /* +590C: long: accumulated when nonzero */
    uint32_t tick_fixed_offset; /* +5910 */
    uint32_t menu_time_saved; /* +5914: long: sample copied by C10CFE */
    uint32_t redraw_state_long; /* +5918: long */
    uint8_t unknown_C4591C[12];
    uint16_t menu_table_status; /* +5928: word returned by the source volume-info check */
    uint16_t origin_angle_history; /* +592A */
    uint16_t recorder_count; /* +592C: word: cleared when the recorder is reset ($C09266) */
    uint8_t unknown_C4592E[2];
    uint16_t playback_count; /* +5930: word: cleared with it */
    uint32_t extra; /* +5932 */
    ScreenPair target_mark; /* merged */
    union GAME_PACKED {
        uint32_t selection_marker; /* +593A: word: set to -1 with the selection */
        struct GAME_PACKED {
            int16_t selection_marker_word; /* +593A: word: set to -1 with the selection; the marker's x (memory order, as copied from TARGET_MARK) */
            int16_t selection_marker_02;
        } s593A;
    } u593A; /* +593A */
    ScreenPair postflight_mark; /* merged */
    ScreenPair seeker_mark; /* $C45942 */
    uint16_t load_trim; /* +5946: word: added to the load readout when beyond +-1 */
    int16_t condition_key_a; /* +5948: word: first key of the condition tables */
    int16_t condition_key_b; /* +594A: word: second key */
    uint16_t grid_origin_x; /* +594C: word: low byte = grid column */
    uint16_t grid_origin_z; /* +594E: word: low byte = grid row */
    uint16_t stick_raw; /* +5950: word: last JOY1DAT */
    uint16_t message_colour; /* +5952 */
    union GAME_PACKED {
        uint16_t current_colour; /* +5954: word: colour bits of the object being drawn */
        struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

            uint8_t current_colour_01;
            uint8_t unknown_C45954[1];
#else

            uint8_t unknown_C45954[1];
            uint8_t current_colour_01;
#endif

        } s5954;
    } u5954; /* +5954 */
    union GAME_PACKED {
        uint16_t poly_plane_bits; /* +5956: word: colour bits still to composite, one per plane */
        struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

            uint8_t poly_plane_bits_01;
            uint8_t unknown_C45956[1];
#else

            uint8_t unknown_C45956[1];
            uint8_t poly_plane_bits_01;
#endif

        } s5956;
    } u5956; /* +5956 */
    ScreenPair projected_pair; /* merged */
    uint16_t grid_z_shown; /* +595C: word: the grid row readout's value */
    uint16_t grid_x_shown; /* +595E: word: the grid column readout's value */
    uint8_t *poly_mask_end; /* +5960: long: last word of the mask buffer (descending blits) */
    uint8_t *poly_mask_source; /* +5964: long: mask word the compositing blit starts from */
    uint32_t poly_plane_offset; /* +5968: long: byte offset of the same word within a plane */
    uint8_t unknown_C4596C[2];
    uint16_t poly_blit_size; /* +596E: word: BLTSIZE covering the polygon's bounding box */
    int16_t poly_edges_left; /* +5970: word: edge counter */
    uint8_t unknown_C45972[10];
    int16_t poly_min_x; /* +597C: word: left column less one */
    int16_t poly_max_x; /* +597E: word: polygon bounds, right column */
    uint16_t poly_min_y; /* +5980: word: polygon bounds, top row */
    uint16_t poly_max_y; /* +5982: word: polygon bounds, bottom row ($C301F6) */
    uint16_t line_last_row; /* +5984: word: last row lines may reach */
    uint16_t span_origin; /* +5986: word: added to a span position (default $32) */
    int16_t span_origin_y; /* +5988: word */
    uint8_t unknown_C4598A[2];
    int16_t hud_centre_x; /* +598C: word: the HUD's centre column */
    uint8_t unknown_C4598E[8];
    uint16_t record_word_a; /* +5996: word: accumulated since the last pass */
    uint16_t record_word_b; /* +5998: word */
    union GAME_PACKED {
        uint8_t bytes[2]; /* the word of event flags, high byte first, as the 68000 holds it */
        uint8_t event_flag_byte_byte; /* +599A: byte: bit 3 set by $C08394 */
    } u599A; /* +599A */
    union GAME_PACKED {
        uint8_t bytes[2]; /* the pending command word, high byte first */
        uint8_t pending_command_word_b_byte;
    } u599C; /* +599C */
    uint16_t error_code; /* +599E: word: set to $46 on a misaligned glyph */
    uint16_t compass_degrees; /* +59A0: word: heading in whole degrees */
    uint16_t tape_shown; /* +59A2: word: the compass tape's cache (bit 15 drawn) */
    int16_t gauge_shown; /* +59A4: word: the gauge level last kept */
    uint16_t gauge_shown_02; /* +59A6 */
    uint16_t gauge_shown_04; /* +59A8 */
    uint16_t hud_line_index; /* +59AA: word: 4 x the HUD frame line being drawn */
    uint16_t primary_offset; /* +59AC */
    uint16_t alternate_offset; /* +59AE */
    uint16_t alternate_offset_59B0; /* +59B0 */
    int16_t comparison; /* +59B2 */
    union GAME_PACKED {
        uint16_t stream_mode; /* +59B4: word: $57 skips a word in the face stream */
        struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

            uint8_t stream_mode_01;
            uint8_t unknown_C459B4[1];
#else

            uint8_t unknown_C459B4[1];
            uint8_t stream_mode_01;
#endif

        } s59B4;
    } u59B4; /* +59B4 */
    uint16_t script_record; /* +59B6: word: offset of the record the script shows */
    uint16_t script_record_02; /* +59B8 */
    uint16_t origin_selected_offset; /* +59BA */
    union GAME_PACKED {
        uint32_t cell_packet;
        GAME_HIGH_WORD(uint16_t, cell_packet_word);
    } u59BC; /* +59BC */
    int16_t selected_record; /* +59C0: word: byte offset of the selected record, or -1 ($C230B0) */
    uint16_t context_record; /* +59C2: word: offset of the record a context view may follow */
    uint16_t info_page; /* +59C4: word: 1 altitude, 2 heading, 3 speed of the selected record (bit 15 new); 0 or -1 none */
    uint8_t *last_placement; /* +59C6 */
    uint8_t *list_write; /* +59CA: long: next free entry */
    union GAME_PACKED { int16_t group_list_w[48]; uint8_t group_list[96]; }; /* +59CE */
    uint8_t *list_end; /* +5A2E: long: end of the level list being scanned */
    uint8_t *bound_record; /* +5A32: long: record whose component is tested */
    const uint8_t *control_stream; /* +5A36 */
    const uint8_t *aux; /* +5A3A */
    uint16_t matrix_row_scales; /* +5A3E: word[3]: per-row scale, 8 fraction bits */
    uint16_t matrix_row_scales_02; /* +5A40 */
    uint16_t zoom_scale; /* +5A42: word: $20 (wide) .. $80 */
    uint8_t unknown_C45A44[8];
    Point3 normalized; /* merged */
    uint32_t control_vector[3]; /* +5A52 */
    uint16_t control_vector_0c; /* +5A5E */
    uint16_t tracked_view; /* +5A60: word: VIEW_RECORD | VIEW_SIDE last aimed at */
    Point3L target_point; /* merged */
    uint32_t position_bias_08; /* +5A6E */
    Point3 projection_words; /* merged */
    int32_t projection_y; /* +5A78: long: its y */
    Point3L projection_origin; /* merged */
    union GAME_PACKED {
        int32_t attitude_a; /* +5A88: long: angle, 1/80 degree (>> 3 = tenths) */
        struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

            uint16_t display_mode_zero_threshold;
            uint8_t unknown_C45A88[2];
#else

            uint8_t unknown_C45A88[2];
            uint16_t display_mode_zero_threshold;
#endif
 /* +5A8A: fallback limit in mode zero ($C0DA5A) */
        } s5A88;
        int32_t attitude[3]; /* the three angles: +5A88, heading at +5A8C, +5A90 */
        struct GAME_PACKED {
            int32_t first;
            union GAME_PACKED {
                uint32_t heading_angle; /* +5A8C: long: low word is the heading used outside contexts */
                struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

                    uint16_t heading_angle_02;
                    uint8_t unknown_C45A8C[2];
#else

                    uint8_t unknown_C45A8C[2];
                    uint16_t heading_angle_02;
#endif

                } s5A8C;
            } u5A8C; /* +5A8C */
            union GAME_PACKED {
                int32_t attitude_b; /* +5A90: long: angle, 1/80 degree */
                struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

                    uint16_t display_selection_threshold;
                    uint8_t unknown_C45A90[2];
#else

                    uint8_t unknown_C45A90[2];
                    uint16_t display_selection_threshold;
#endif
 /* +5A92: branch-five selector limit ($C0D9B2) */
                } s5A90;
            } u5A90; /* +5A90 */
        } v;
    } u5A88; /* +5A88 */
    uint16_t view_pan; /* +5A94: word: 1/80 degree, limited to 270..90 through 0 */
    uint16_t view_rotate; /* +5A96: word: 1/80 degree, full circle */
    uint8_t unknown_C45A98[8];
    uint16_t view_rotate_0a; /* +5AA0 */
    uint16_t view_rotate_0c; /* +5AA2 */
    uint16_t view_rotate_0e; /* +5AA4 */
    uint8_t unknown_C45AA6[16];
    uint16_t view_depth; /* +5AB6: word: the last view-rotated point's depth (row 3) */
    int16_t bound_shift; /* +5AB8: word: shift for the bound offsets */
    uint16_t distance_gate; /* +5ABA */
    uint8_t unknown_C45ABC[4];
    uint16_t tracked_pitch; /* +5AC0: word: track_direction's elevation angle */
    uint16_t tracked_heading; /* +5AC2: word: track_direction's azimuth angle */
    uint8_t unknown_C45AC4[2];
    Point3 clip_point; /* $C45AC6 */
    int32_t divide_numerator; /* +5ACC: long */
    int16_t divide_denominator; /* +5AD0: word */
    int16_t divide_quotient; /* +5AD2: word: rounded to nearest, halves away from zero */
    uint16_t cell_timer; /* +5AD4: word: set to $50 by the check */
    uint16_t post_input_countdown; /* +5AD6: word: negative once expired */
    uint8_t unknown_C45AD8[6];
    uint16_t message_shown; /* +5ADE: word: entry shown this step (flashing alternates it) */
    uint16_t message_code; /* +5AE0: word: message wanted; low byte = entry, bit 15 flashes, 14 times out, 12 flashes slowly */
    uint16_t message_loaded; /* +5AE2: word: the code whose entry is loaded */
    uint16_t message_drawn; /* +5AE4: word: the MESSAGE_TABLE entry last copied to MESSAGE_LINE */
    uint16_t readout_value; /* +5AE6: word: 800000 / divisor, 9999 above $7FFF */
    uint16_t readout_minimum; /* +5AE8: word */
    union GAME_PACKED { int16_t unknown_C45AEA_w[4]; uint8_t unknown_C45AEA[8]; };
    uint32_t readout_sample; /* +5AF2: two longs, copied to READOUT_SOURCE_VALID.. */
    union GAME_PACKED {
        uint32_t sample_fraction;
        struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

            union GAME_PACKED {
                uint16_t scene_dispatch_bits; /* +5AF8: word: two small signed coordinate adjustments ($C28CAE) */
                struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

                    uint8_t scene_dispatch_bits_01;
                    uint8_t unknown_C45AF8[1];
#else

                    uint8_t unknown_C45AF8[1];
                    uint8_t scene_dispatch_bits_01;
#endif

                } s5AF8;
            } u5AF8;
            uint8_t unknown_C45AF6[2];
#else

            uint8_t unknown_C45AF6[2];
            union GAME_PACKED {
                uint16_t scene_dispatch_bits; /* +5AF8: word: two small signed coordinate adjustments ($C28CAE) */
                struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

                    uint8_t scene_dispatch_bits_01;
                    uint8_t unknown_C45AF8[1];
#else

                    uint8_t unknown_C45AF8[1];
                    uint8_t scene_dispatch_bits_01;
#endif

                } s5AF8;
            } u5AF8;
#endif

        } s5AF6;
    } u5AF6; /* +5AF6 */
    uint32_t readout_source_valid; /* +5AFA: long: negative until a first sample */
    union GAME_PACKED { uint32_t poll_fraction_l[1]; uint8_t poll_fraction[4]; }; /* +5AFE */
    uint32_t previous_seconds; /* +5B02 */
    union GAME_PACKED { uint32_t previous_fraction_l[1]; uint8_t previous_fraction[4]; }; /* +5B06 */
    uint32_t readout_divisor; /* +5B0A: long */
    uint16_t partial_total; /* +5B0E */
    uint32_t elapsed_total; /* +5B10 */
    uint32_t notified_total; /* +5B14 */
    int16_t scene_dispatch_shift_x; /* +5B18: word: first coordinate adjustment ($C28CA6/$C28CC6) */
    int16_t scene_dispatch_shift_z; /* +5B1A: word: second coordinate adjustment ($C28CA8/$C28CEE) */
    int16_t scene_dispatch_variant; /* +5B1C: word: retained variant when SEQUENCE_FLAG is set ($C2877A) */
    uint32_t display_value; /* +5B1E: long: value to show ($C25A08) */
    union GAME_PACKED {
        uint32_t display_value_bcd; /* +5B22: long: the same as eight packed BCD digits */
        struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

            union GAME_PACKED {
                uint16_t display_value_bcd_02;
                struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

                    uint8_t display_value_bcd_03;
                    uint8_t unknown_C45B24[1];
#else

                    uint8_t unknown_C45B24[1];
                    uint8_t display_value_bcd_03;
#endif

                } s5B24;
            } u5B24;
 /* +5B22: long: the same as eight packed BCD digits */
            uint8_t unknown_C45B23[1];
            uint8_t display_value_bcd_byte;
#else

            uint8_t display_value_bcd_byte; /* +5B22: long: the same as eight packed BCD digits */
            uint8_t unknown_C45B23[1];
            union GAME_PACKED {
                uint16_t display_value_bcd_02;
                struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

                    uint8_t display_value_bcd_03;
                    uint8_t unknown_C45B24[1];
#else

                    uint8_t unknown_C45B24[1];
                    uint8_t display_value_bcd_03;
#endif

                } s5B24;
            } u5B24;
#endif

        } s5B22;
        uint8_t bytes[4];
    } u5B22; /* +5B22 */
    uint32_t postflight_bcd_tick; /* +5B26: long: postflight tape's BCD tick scratch */
    int16_t bound_offset_x[3]; /* +5B2A: word */
    union GAME_PACKED {
        struct GAME_PACKED {
            uint32_t shadow_offset_x; /* +5B30: long: added (scaled) to a shadow's x */
            int32_t shadow_offset_y; /* +5B34: long */
            int32_t shadow_offset_z; /* +5B38: long: added (scaled) to a shadow's z */
        };
        int32_t shadow_offset[3]; /* the same three longs by axis */
    };
    int32_t position_level; /* +5B3C: long: (+$18 + POSITION_BIAS) >> shift */
    int16_t magnitude; /* +5B40: word: the last magnitude3 result */
    uint16_t player_limit; /* +5B42: word: reset to $7FFF */
    int16_t postflight_range_last; /* +5B44: word: previous record +$4A used by the postflight rate */
    int16_t range_rate; /* +5B46: word: the change in the target's range (record +$4A) */
    uint8_t unknown_C45B48[8];
    union GAME_PACKED {
        uint32_t warning_causes; /* +5B50: long: low byte bit 0 low fuel, 1 fuel critical, 6 fuel exhausted, 7 stall */
        struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

            uint8_t matrix_side_status;
            uint8_t unknown_C45B50[3];
#else

            uint8_t unknown_C45B50[3];
            uint8_t matrix_side_status;
#endif
 /* +5B53: byte: $C1342C state bits */
        } s5B50;
    } u5B50; /* +5B50 */
    union GAME_PACKED {
        uint32_t event_bits; /* +5B54: long: event bits; low byte bit 2 message sound, bit 3 its flash-off sound */
        struct GAME_PACKED {
            uint8_t unknown_C45B54[2];
            uint8_t event_bits_02;
            uint8_t matrix_side_event_status; /* +5B57: byte: $C1342C bit 5 */
        } s5B54;
    } u5B54; /* +5B54 */
    union GAME_PACKED {
        uint32_t command_gear_gate;
        struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

            uint8_t sound_flags;
            uint8_t command_gear_gate_02;
            uint8_t unknown_C45B58[2];
#else

            uint8_t unknown_C45B58[2];
            uint8_t command_gear_gate_02;
            uint8_t sound_flags;
#endif
 /* +5B5B: byte: enables: bit 1 engine, 2 alert tone, 4 noise, 6 scripted */
        } s5B58;
    } u5B58; /* +5B58 */
    uint8_t unknown_C45B5C[2];
    uint16_t matrix_side_target_x; /* +5B5E: word: first table target */
    uint16_t matrix_side_target_y; /* +5B60: word: second table target */
    uint16_t matrix_side_target_z; /* +5B62: word: third table target */
    uint32_t sqrt_input; /* +5B64: long */
    uint16_t sqrt_result; /* +5B68: word */
    uint8_t unknown_C45B6A[10];
    uint8_t posted_time; /* +5B74: byte: that message's time */
    uint8_t unknown_C45B75[27];
    Matrix3 matrix_transform_rotation; /* merged */
    Matrix3L matrix_transform_product; /* $C45BA2 */
    int16_t bound_matrix[9]; /* +5BC6: word[9]: the bound record's own rotation (8 fraction bits) */
    Matrix3 view_angle_matrix; /* merged */
    Matrix3 display_candidate_matrix_wide; /* $C45BEA */
    Matrix3 list_matrix; /* $C45BFC */
    Matrix3 view_matrix; /* $C45C0E */
    Matrix3 camera_matrix; /* $C45C20 */
    Observer observer; /* $C45C32 */
    int32_t origin_smoothed_delta; /* +5C4A */
    uint32_t origin_auxiliary_delta; /* +5C4E */
    uint32_t origin_auxiliary_delta_04; /* +5C52 */
    uint32_t origin_candidate_triple[7]; /* +5C56 */
    int16_t slot_table[640]; /* +5C72: 20 slots of 64 bytes; every field is a word or a long of words (the flag word is at +26) */
    uint8_t at_C46172[6]; /* +6172 */
    uint8_t at_C46178[8]; /* +6178 */
    uint16_t var_C46180; /* +6180 */
    uint16_t list_count; /* +6182: word: entries in the list at LIST_BUFFER ($C25864) */
    ControlRecord control[16]; /* $C46184: the sixteen control records */
    union GAME_PACKED {
        uint32_t workspace_records; /* +8184: sixteen 32-byte records */
        int16_t workspace_records_word; /* +8184: sixteen 32-byte records */
        uint8_t bytes[524]; /* the workspace records and what follows ($C48184-$C4838F) */
        uint32_t longs[131];
    } u8184; /* +8184 */
    union GAME_PACKED {
        int16_t display_vertex_base; /* +8390: packed view-space triplets for display stream */
        uint8_t display_vertex_base_byte; /* +8390: packed view-space triplets for display stream */
        uint8_t bytes[10752]; /* the view-space vertex workspace ($C48390-$C4AD8F) */
        int16_t words[5376];
    } u8390; /* +8390 */
    uint32_t strip_points[3]; /* +AD90 */
    uint32_t strip_points_0c[381]; /* +AD9C */
    union GAME_PACKED {
        uint32_t poly_vertices; /* +B390: word count, then (x, y) word pairs */
        struct GAME_PACKED {
            uint16_t poly_vertices_word; /* +B390: word count, then (x, y) word pairs */
            union GAME_PACKED {
                uint32_t poly_vertices_02;
                struct GAME_PACKED {
                    int16_t poly_vertices_02_word;
                    union GAME_PACKED {
                        uint32_t poly_vertices_04;
                        struct GAME_PACKED {
                            int16_t poly_vertices_04_word;
                            int16_t poly_vertices_06;


                        } sB394;
                    } uB394;
                } sB392;
            } uB392;
        } sB390;
        int16_t words[81]; /* the whole polygon-vertex buffer by word ($B390-$B431) */
        uint8_t bytes[162];
    } uB390; /* +B390 */
    uint16_t display_secondary_record; /* +B432: selected wide record copy ($C2FF2E) */
    uint32_t display_secondary_record_02[343]; /* $C4B434 */
    union GAME_PACKED { int16_t corner_screen_w[768]; uint8_t corner_screen[1536]; }; /* $C4B990 */
    ClipInput clip_input; /* $C4BF90: word shift, word count, then the vertices */
    union GAME_PACKED { int16_t unknown_C4C58E_w[2]; uint8_t unknown_C4C58E[4]; };
    SegmentPoints segment_points; /* $C4C592: two view-space points of a segment */
    union GAME_PACKED { int16_t unknown_C4C59E_w[2297]; uint8_t unknown_C4C59E[4594]; };
    uint8_t *descriptor_pointers[11]; /* +D790: the eleven packet pointers */
    DescriptorPacket descriptor_packets[11]; /* $C4D7BC */
    union GAME_PACKED {
        int32_t list_buffer;
        uint16_t list_buffer_word;
        uint8_t bytes[1120]; /* the level list buffer ($E2BC-$E71B) */
        uint16_t words[560];
        int32_t longs[280];
    } uE2BC; /* +E2BC */
    uint16_t postflight_point_table; /* +E71C */
    uint8_t unknown_C4E71E[38];
    uint16_t postflight_point_table_28; /* +E744 */
    uint8_t unknown_C4E746[50];
    union GAME_PACKED {
        uint32_t depth_keys_source; /* +E778: 22 words: keys of this frame, negative = unused */
        uint16_t depth_keys_source_word; /* +E778: 22 words: keys of this frame, negative = unused */
        uint16_t words[22];
    } uE778; /* +E778 */
    uint32_t depth_keys[11]; /* +E7A4: working copy; values follow at +$2C */
    uint16_t depth_values[44]; /* +E7D0 */
    int16_t depth_order[22]; /* +E828: output: values, far to near */
    union GAME_PACKED {
        uint32_t crossing_counts; /* +E854: word[4]: crossings through y = z, x = z, y = -z, x = -z */
        int16_t crossing_counts_word; /* +E854: word[4]: crossings through y = z, x = z, y = -z, x = -z */
        uint32_t longs[4];
        int16_t words[8]; /* the counts, then at +E85C the corner of each plane's last crossing */
    } uE854; /* +E854 */
    uint8_t unknown_C4E864[16];
    uint8_t clip_flags; /* +E874: byte[4] started, byte[4] passed, per stage */
    uint8_t unknown_C4E875[3];
    uint8_t clip_flags_04; /* +E878 */
    uint8_t unknown_C4E879[151];
    int16_t unknown_C4E879_0097[60];
    uint16_t cache_count; /* +E988 */
    int16_t selected_list; /* +E98A */
    uint8_t unknown_C4E98C[30];
    union GAME_PACKED { int16_t primary_list_w[840]; uint8_t primary_list[1680]; }; /* +E9AA */
    union GAME_PACKED { int16_t alternate_list_at_w[840]; uint8_t alternate_list_at[1680]; }; /* +F03A */
    int16_t alternate_list[840]; /* +F6CA */
    int16_t anchor_index; /* +FD5A */
    int16_t suffix_index; /* +FD5C */
    int16_t classified_count; /* +FD5E */
    uint8_t unknown_C4FD60[64];
    uint16_t classified_count_42; /* +FDA0 */
    uint16_t menu_return_word; /* +FDA2: word cleared by C10362's non-125 return path */
    uint8_t *recorder_start; /* +FDA4: long: stick byte buffer */
    uint32_t recorder_size; /* +FDA8: long */
    uint8_t *recorder_cursor; /* +FDAC: long */
    uint8_t *recorder_words; /* +FDB0: long: word pair buffer */
    uint8_t *recorder_word_cursor; /* +FDB4: long */
    uint8_t *playback_words; /* +FDB8: long: word pair being played back */
    uint8_t *playback_bytes; /* +FDBC: long: stick byte being played back */
    uint8_t unknown_C4FDC0[4];
    uint8_t *mode_file_info_pointer; /* +FDC4: source C0EF08's allocated volume-info buffer */
    uint8_t unknown_C4FDC8[8];
    uint8_t history_count; /* +FDD0: byte: 0-6 entries filled */
    uint8_t history_next; /* +FDD1: byte: 0-5 next slot */
    uint16_t history_record; /* +FDD2: word: record offset the history follows */
    uint8_t at_C4FDD4[72]; /* +FDD4 */
    uint8_t *circle_spans_ptr; /* +FE1C: long: work table of left/right extents by row */
    uint8_t unknown_C4FE20[8];
    uint8_t *voice_table[4]; /* +FE28: long[4]: voice record per channel ($C4FFB4) */
    uint8_t *voice_slots[4]; /* +FE38: long[4]: the voice playing on each channel */
    ChannelRecord channel_records[4]; /* $C4FE48 */
    uint8_t unknown_C4FEB8[110];
    union GAME_PACKED {
        uint32_t master_volume; /* +FF26: long: 0-63, 16.16; limits every voice ($C501E0) */
        GAME_HIGH_WORD(int16_t, master_volume_word); /* +FF26: the long's integer half */
    } uFF26; /* +FF26 */    uint8_t unknown_C4FF2A[214];
    /* $C50000 */
    uint8_t unknown_C50000[1042];
    uint16_t var_C50412; /* +412 */
    uint8_t unknown_C50414[1892];
    VoiceStep sound_programs[43]; /* $C50B78: the voice programs (sounds 4, 6, 10, 11, 12); several operands are set at run time */
    uint8_t unknown_C50CD0[17200];
    uint8_t sample_bank_a[0xB000]; /* $C55000: sound samples read from the disk */
    uint8_t unknown_C60000[0x1E000];
    uint8_t sample_bank_b[0x2000]; /* $C7E000 */
} GameData;
GAME_RECORD_SIZE(GameData, 0x80000);
GAME_FIELD_AT(GameData, model_data, model_data, 0x34A50);
GAME_FIELD_AT(GameData, grid_table_near, grid_table_near, 0x28124);
GAME_FIELD_AT(GameData, grid_pairs, grid_pairs, 0x286D0);
GAME_FIELD_AT(GameData, sound_programs, sound_programs, 0x50B78);
GAME_FIELD_AT(GameData, channel_records, channel_records, 0x4FE48);
GAME_FIELD_AT(GameData, instrument_header, instrument_header, 0x1AB0C);
GAME_FIELD_AT(GameData, frame_header, frame_header, 0x1AB3C);
GAME_FIELD_AT(GameData, hud_frame_points, hud_frame_points, 0x34560);
GAME_FIELD_AT(GameData, model_descriptors, model_descriptors, 0x22048);
GAME_FIELD_AT(GameData, control, control, 0x46184);
GAME_FIELD_AT(GameData, pair_masks, pair_masks, 0x2F7C6);
GAME_FIELD_AT(GameData, descriptor_packets, descriptor_packets, 0x4D7BC);
GAME_FIELD_AT(GameData, sample_bank_a, sample_bank_a, 0x55000);
GAME_FIELD_AT(GameData, sample_bank_b, sample_bank_b, 0x7E000);
GAME_FIELD_AT(GameData, observer, observer, 0x45C32);
GAME_FIELD_AT(GameData, menu_file_name, menu_file_name, 0x8028);
GAME_FIELD_AT(GameData, static_palette, static_palette, 0x84D0);
GAME_FIELD_AT(GameData, fade_palettes, fade_palettes, 0x8510);
GAME_FIELD_AT(GameData, model_data_8, model_data_8, 0x8718);
GAME_FIELD_AT(GameData, at_C089F0, at_C089F0, 0x89F0);
GAME_FIELD_AT(GameData, model_data_b, model_data_b, 0xDB50);
GAME_FIELD_AT(GameData, at_C0DDAE, at_C0DDAE, 0xDDAE);
GAME_FIELD_AT(GameData, conditions_a, conditions_a, 0x9B48);
GAME_FIELD_AT(GameData, conditions_b, conditions_b, 0x9D78);
GAME_FIELD_AT(GameData, control_deltas, control_deltas, 0x1D764);
GAME_FIELD_AT(GameData, origin_pairs_a, origin_pairs_a, 0x1D78E);
GAME_FIELD_AT(GameData, origin_pairs_b, origin_pairs_b, 0x1D822);
GAME_FIELD_AT(GameData, translation_pairs_b, translation_pairs_b, 0x1D876);
GAME_FIELD_AT(GameData, template_pairs, template_pairs, 0x1D8B6);
GAME_FIELD_AT(GameData, at_C23622, at_C23622, 0x23622);
GAME_FIELD_AT(GameData, at_C2366A, at_C2366A, 0x2366A);
GAME_FIELD_AT(GameData, at_C23A26, at_C23A26, 0x23A26);
GAME_FIELD_AT(GameData, at_C23A32, at_C23A32, 0x23A32);
GAME_FIELD_AT(GameData, at_C23A56, at_C23A56, 0x23A56);
GAME_FIELD_AT(GameData, month_names, month_names, 0x24E08);
GAME_FIELD_AT(GameData, matrix_route_table, matrix_route_table, 0x2DCC2);
GAME_FIELD_AT(GameData, matrix_route_special_table, matrix_route_special_table, 0x2DD04);
GAME_FIELD_AT(GameData, postflight_tuples, postflight_tuples, 0x3128A);
GAME_FIELD_AT(GameData, layout_load, layout_load, 0x31900);
GAME_FIELD_AT(GameData, layout_load_g, layout_load_g, 0x3190C);
GAME_FIELD_AT(GameData, layout_g, layout_g, 0x31918);
GAME_FIELD_AT(GameData, layout_status, layout_status, 0x3191C);
GAME_FIELD_AT(GameData, layout_altitude, layout_altitude, 0x31928);
GAME_FIELD_AT(GameData, layout_speed, layout_speed, 0x31948);
GAME_FIELD_AT(GameData, layout_speed_c, layout_speed_c, 0x31958);
GAME_FIELD_AT(GameData, layout_heading, layout_heading, 0x31974);
GAME_FIELD_AT(GameData, layout_three, layout_three, 0x3198C);
GAME_FIELD_AT(GameData, layout_five, layout_five, 0x31994);
GAME_FIELD_AT(GameData, layout_eight, layout_eight, 0x31998);
GAME_FIELD_AT(GameData, layout_zoom, layout_zoom, 0x31A1C);
GAME_FIELD_AT(GameData, layout_grid_x, layout_grid_x, 0x31A24);
GAME_FIELD_AT(GameData, layout_grid_z, layout_grid_z, 0x31A38);
GAME_FIELD_AT(GameData, at_C31A4C, at_C31A4C, 0x31A4C);
GAME_FIELD_AT(GameData, text_g, text_g, 0x31E5E);
GAME_FIELD_AT(GameData, text_in_range, text_in_range, 0x31E5F);
GAME_FIELD_AT(GameData, text_shoot, text_shoot, 0x31E65);
GAME_FIELD_AT(GameData, text_blank, text_blank, 0x326B8);
GAME_FIELD_AT(GameData, text_alt, text_alt, 0x326D3);
GAME_FIELD_AT(GameData, text_hdg, text_hdg, 0x326D8);
GAME_FIELD_AT(GameData, text_spd, text_spd, 0x326DD);
GAME_FIELD_AT(GameData, text_mig29, text_mig29, 0x326E2);
GAME_FIELD_AT(GameData, text_mig25, text_mig25, 0x326E9);
GAME_FIELD_AT(GameData, text_af1, text_af1, 0x326F0);
GAME_FIELD_AT(GameData, text_f16, text_f16, 0x326F7);
GAME_FIELD_AT(GameData, text_cruise, text_cruise, 0x326FE);
GAME_FIELD_AT(GameData, text_no_sig, text_no_sig, 0x32705);
GAME_FIELD_AT(GameData, text_707, text_707, 0x3270C);
GAME_FIELD_AT(GameData, text_767, text_767, 0x32713);
GAME_FIELD_AT(GameData, layout_altitude_tick, layout_altitude_tick, 0x33258);
GAME_FIELD_AT(GameData, layout_speed_tick, layout_speed_tick, 0x33264);
GAME_FIELD_AT(GameData, layout_altitude_value, layout_altitude_value, 0x33270);
GAME_FIELD_AT(GameData, layout_altitude_label, layout_altitude_label, 0x3328C);
GAME_FIELD_AT(GameData, layout_speed_value, layout_speed_value, 0x33294);
GAME_FIELD_AT(GameData, layout_speed_label, layout_speed_label, 0x332A8);
GAME_FIELD_AT(GameData, altitude_label, altitude_label, 0x33418);
GAME_FIELD_AT(GameData, speed_label, speed_label, 0x33642);
GAME_FIELD_AT(GameData, layout_heading_tick, layout_heading_tick, 0x33A16);
GAME_FIELD_AT(GameData, jitter_steps, jitter_steps, 0x34540);
GAME_FIELD_AT(GameData, box_corners, box_corners, 0x3458C);
GAME_FIELD_AT(GameData, range_ring, range_ring, 0x3494C);
GAME_FIELD_AT(GameData, range_point, range_point, 0x34976);
GAME_FIELD_AT(GameData, symbol_small, symbol_small, 0x349D0);
GAME_FIELD_AT(GameData, message_table, message_table, 0x3D0A0);
GAME_FIELD_AT(GameData, matrix_side_zero_targets, matrix_side_zero_targets, 0x3D690);
GAME_FIELD_AT(GameData, large_glyphs, large_glyphs, 0x3D8FC);
GAME_FIELD_AT(GameData, large_glyph_rows, large_glyph_rows, 0x3D97C);
GAME_FIELD_AT(GameData, matrix_angle_table_mid, matrix_angle_table_mid, 0x3DF98);
GAME_FIELD_AT(GameData, matrix_angle_table_coarse, matrix_angle_table_coarse, 0x3E3E8);
GAME_FIELD_AT(GameData, menu_available_codes, menu_available_codes, 0x3ED00);
GAME_FIELD_AT(GameData, at_C3F558, at_C3F558, 0x3F558);
GAME_FIELD_AT(GameData, at_C3F583, at_C3F583, 0x3F583);
GAME_FIELD_AT(GameData, at_C3F5D9, at_C3F5D9, 0x3F5D9);
GAME_FIELD_AT(GameData, at_C3F601, at_C3F601, 0x3F601);
GAME_FIELD_AT(GameData, at_C3F629, at_C3F629, 0x3F629);
GAME_FIELD_AT(GameData, at_C3F655, at_C3F655, 0x3F655);
GAME_FIELD_AT(GameData, at_C3F67F, at_C3F67F, 0x3F67F);
GAME_FIELD_AT(GameData, at_C3F69D, at_C3F69D, 0x3F69D);
GAME_FIELD_AT(GameData, selector_map, selector_map, 0x41170);
GAME_FIELD_AT(GameData, row_helpers, row_helpers, 0x41180);
GAME_FIELD_AT(GameData, cursor_map, cursor_map, 0x411A0);
GAME_FIELD_AT(GameData, group_helpers, group_helpers, 0x411B0);
GAME_FIELD_AT(GameData, control_translate, control_translate, 0x411F0);
GAME_FIELD_AT(GameData, root_route, root_route, 0x4124E);
GAME_FIELD_AT(GameData, root_normal, root_normal, 0x414B0);
GAME_FIELD_AT(GameData, root_derived, root_derived, 0x42092);
GAME_FIELD_AT(GameData, context_position_presets, context_position_presets, 0x42A54);
GAME_FIELD_AT(GameData, at_C42A96, at_C42A96, 0x42A96);
GAME_FIELD_AT(GameData, at_C457FB, at_C457FB, 0x457FB);
GAME_FIELD_AT(GameData, at_C4588D, at_C4588D, 0x4588D);
GAME_FIELD_AT(GameData, seeker_mark, seeker_mark, 0x45942);
GAME_FIELD_AT(GameData, matrix_transform_product, matrix_transform_product, 0x45BA2);
GAME_FIELD_AT(GameData, display_candidate_matrix_wide, display_candidate_matrix_wide, 0x45BEA);
GAME_FIELD_AT(GameData, list_matrix, list_matrix, 0x45BFC);
GAME_FIELD_AT(GameData, view_matrix, view_matrix, 0x45C0E);
GAME_FIELD_AT(GameData, camera_matrix, camera_matrix, 0x45C20);
GAME_FIELD_AT(GameData, corner_screen, corner_screen, 0x4B990);
GAME_FIELD_AT(GameData, random_seed, random_seed, 0x7288);
GAME_FIELD_AT(GameData, menu_file_ready, menu_file_ready, 0x8010);
GAME_FIELD_AT(GameData, wheel_table_1, wheel_table_1, 0x80BC);
GAME_FIELD_AT(GameData, wheel_table_2, wheel_table_2, 0x80DC);
GAME_FIELD_AT(GameData, wheel_table_3, wheel_table_3, 0x80FC);
GAME_FIELD_AT(GameData, keyboard_release_handle, keyboard_release_handle, 0x8134);
GAME_FIELD_AT(GameData, keyboard_input_handle, keyboard_input_handle, 0x815C);
GAME_FIELD_AT(GameData, raw_key_latch, raw_key_latch, 0x8182);
GAME_FIELD_AT(GameData, max_y_2de, max_y_2de, 0x8490);
GAME_FIELD_AT(GameData, sound_voices, sound_voices, 0xA438);
GAME_FIELD_AT(GameData, display_candidate_inputs, display_candidate_inputs, 0xD720);
GAME_FIELD_AT(GameData, mode_branch, mode_branch, 0xFFDE);
GAME_FIELD_AT(GameData, at_C00000, at_C00000, 0x0);
GAME_FIELD_AT(GameData, at_C07FE4, at_C07FE4, 0x7FE4);
GAME_FIELD_AT(GameData, at_C08012, at_C08012, 0x8012);
GAME_FIELD_AT(GameData, at_C0801D, at_C0801D, 0x801D);
GAME_FIELD_AT(GameData, input_min_x, input_min_x, 0x81AC);
GAME_FIELD_AT(GameData, input_min_y, input_min_y, 0x81AE);
GAME_FIELD_AT(GameData, input_max_x, input_max_x, 0x81B0);
GAME_FIELD_AT(GameData, input_max_y, input_max_y, 0x81B2);
GAME_FIELD_AT(GameData, menu_outcome_case_table, menu_outcome_case_table, 0x10828);
GAME_FIELD_AT(GameData, wheel_a, wheel_a, 0x11C32);
GAME_FIELD_AT(GameData, wheel_b, u1C34.wheel_b, 0x11C34);
GAME_FIELD_AT(GameData, wheel_b_01, u1C34.s1C34.wheel_b_01, 0x11C35);
GAME_FIELD_AT(GameData, wheel_c, wheel_c, 0x11C36);
GAME_FIELD_AT(GameData, wheel_d, wheel_d, 0x11C38);
GAME_FIELD_AT(GameData, wheel_length, wheel_length, 0x11C3A);
GAME_FIELD_AT(GameData, stage_callback, stage_callback, 0x1820C);
GAME_FIELD_AT(GameData, current_record, current_record, 0x18210);
GAME_FIELD_AT(GameData, selected_control, selected_control, 0x18214);
GAME_FIELD_AT(GameData, ciaa_port_copy, ciaa_port_copy, 0x1839A);
GAME_FIELD_AT(GameData, var_C1AA9C, var_C1AA9C, 0x1AA9C);
GAME_FIELD_AT(GameData, instrument_object, instrument_object, 0x1AB08);
GAME_FIELD_AT(GameData, instrument_planes, instrument_planes, 0x1AB20);
GAME_FIELD_AT(GameData, panel_mask, panel_mask, 0x1AB34);
GAME_FIELD_AT(GameData, frame_object, frame_object, 0x1AB38);
GAME_FIELD_AT(GameData, frame_planes, frame_planes, 0x1AB50);
GAME_FIELD_AT(GameData, panel_workspace, panel_workspace, 0x1AB60);
GAME_FIELD_AT(GameData, panel_subimages, panel_subimages, 0x1AB64);
GAME_FIELD_AT(GameData, mode_table, mode_table, 0x1AB74);
GAME_FIELD_AT(GameData, expected_length, expected_length, 0x1AB82);
GAME_FIELD_AT(GameData, menu_time_request_08, menu_time_request_08, 0x1AB8C);
GAME_FIELD_AT(GameData, menu_time_request_1c, menu_time_request_1c, 0x1ABA0);
GAME_FIELD_AT(GameData, menu_time_request_20, menu_time_request_20, 0x1ABA4);
GAME_FIELD_AT(GameData, menu_time_request_24, menu_time_request_24, 0x1ABA8);
GAME_FIELD_AT(GameData, keyboard_input_descriptor, keyboard_input_descriptor, 0x1ABAC);
GAME_FIELD_AT(GameData, raw_key_word, raw_key_word, 0x1ABC8);
GAME_FIELD_AT(GameData, external_input_descriptor, external_input_descriptor, 0x1ABCA);
GAME_FIELD_AT(GameData, external_input_release_handle, external_input_release_handle, 0x1ABCE);
GAME_FIELD_AT(GameData, gameport_buffer, gameport_buffer, 0x1ABE8);
GAME_FIELD_AT(GameData, external_input_handle, external_input_handle, 0x1ABEC);
GAME_FIELD_AT(GameData, counter_x, counter_x, 0x1AC06);
GAME_FIELD_AT(GameData, counter_y, counter_y, 0x1AC08);
GAME_FIELD_AT(GameData, view_span_offsets, view_span_offsets, 0x1BAD4);
GAME_FIELD_AT(GameData, grid_adjust_words, grid_adjust_words, 0x1D7E2);
GAME_FIELD_AT(GameData, grid_adjust_bytes, grid_adjust_bytes, 0x1D8D6);
GAME_FIELD_AT(GameData, magnitude_table, magnitude_table, 0x1D9D8);
GAME_FIELD_AT(GameData, shift_table, shift_table, 0x1DF46);
GAME_FIELD_AT(GameData, cache_thresholds, cache_thresholds, 0x1E11E);
GAME_FIELD_AT(GameData, saved_view, saved_view, 0x1821C);
GAME_FIELD_AT(GameData, saved_palette, saved_palette, 0x18232);
GAME_FIELD_AT(GameData, view_save_table, view_save_table, 0x182BA);
GAME_FIELD_AT(GameData, palette_save_table, palette_save_table, 0x182C2);
GAME_FIELD_AT(GameData, at_C1ABF8, at_C1ABF8, 0x1ABF8);
GAME_FIELD_AT(GameData, at_C1ABF9, at_C1ABF9, 0x1ABF9);
GAME_FIELD_AT(GameData, at_C1ABFA, at_C1ABFA, 0x1ABFA);
GAME_FIELD_AT(GameData, at_C1AC02, at_C1AC02, 0x1AC02);
GAME_FIELD_AT(GameData, template_gates_x, template_gates_x, 0x1929C);
GAME_FIELD_AT(GameData, template_gates_y, template_gates_y, 0x19A9C);
GAME_FIELD_AT(GameData, template_gates_z, template_gates_z, 0x1A29C);
GAME_FIELD_AT(GameData, mode_file_read_result, mode_file_read_result, 0x1AB78);
GAME_FIELD_AT(GameData, menu_time_request, menu_time_request, 0x1AB84);
GAME_FIELD_AT(GameData, action_table, action_table, 0x2BAF8);
GAME_FIELD_AT(GameData, turn_rate_tables, turn_rate_tables, 0x2CC2A);
GAME_FIELD_AT(GameData, var_C23174, var_C23174, 0x23174);
GAME_FIELD_AT(GameData, month_names_226, month_names_226, 0x2502E);
GAME_FIELD_AT(GameData, var_C25273, var_C25273, 0x25273);
GAME_FIELD_AT(GameData, var_C27D24, var_C27D24, 0x27D24);
GAME_FIELD_AT(GameData, view_parameter_table, view_parameter_table, 0x295E0);
GAME_FIELD_AT(GameData, zone_areas, u9720.zone_areas, 0x29720);
GAME_FIELD_AT(GameData, zone_areas_word, u9720.zone_areas_word, 0x29720);
GAME_FIELD_AT(GameData, scene_dispatch_table, u97D2.scene_dispatch_table, 0x297D2);
GAME_FIELD_AT(GameData, scene_dispatch_table_byte, u97D2.scene_dispatch_table_byte, 0x297D2);
GAME_FIELD_AT(GameData, shape_point_lists, shape_point_lists, 0x2CEBE);
GAME_FIELD_AT(GameData, shape_point_sets, shape_point_sets, 0x2D03E);
GAME_FIELD_AT(GameData, matrix_depth_scale_table, matrix_depth_scale_table, 0x2DEC2);
GAME_FIELD_AT(GameData, var_C2F342, var_C2F342, 0x2F342);
GAME_FIELD_AT(GameData, var_C2F38A, var_C2F38A, 0x2F38A);
GAME_FIELD_AT(GameData, pixel_masks, pixel_masks, 0x2F766);
GAME_FIELD_AT(GameData, route_table, route_table, 0x2BB98);
GAME_FIELD_AT(GameData, at_C2CF6E, at_C2CF6E, 0x2CF6E);
GAME_FIELD_AT(GameData, at_C2CF95, at_C2CF95, 0x2CF95);
GAME_FIELD_AT(GameData, at_C2CFBC, at_C2CFBC, 0x2CFBC);
GAME_FIELD_AT(GameData, at_C2CFE3, at_C2CFE3, 0x2CFE3);
GAME_FIELD_AT(GameData, at_C2D001, at_C2D001, 0x2D001);
GAME_FIELD_AT(GameData, at_C2D00D, at_C2D00D, 0x2D00D);
GAME_FIELD_AT(GameData, at_C2D019, at_C2D019, 0x2D019);
GAME_FIELD_AT(GameData, at_C2D025, at_C2D025, 0x2D025);
GAME_FIELD_AT(GameData, at_C2D031, at_C2D031, 0x2D031);
GAME_FIELD_AT(GameData, alignment_near, alignment_near, 0x208D4);
GAME_FIELD_AT(GameData, alignment_far, alignment_far, 0x208EC);
GAME_FIELD_AT(GameData, slide_table, slide_table, 0x25572);
GAME_FIELD_AT(GameData, at_C2639C, at_C2639C, 0x2639C);
GAME_FIELD_AT(GameData, at_C263DC, at_C263DC, 0x263DC);
GAME_FIELD_AT(GameData, origin_matrix_table, origin_matrix_table, 0x28F50);
GAME_FIELD_AT(GameData, origin_matrix_class_11, origin_matrix_class_11, 0x28F8C);
GAME_FIELD_AT(GameData, origin_matrix_class_14, origin_matrix_class_14, 0x28FC8);
GAME_FIELD_AT(GameData, origin_matrix_class_30, origin_matrix_class_30, 0x29004);
GAME_FIELD_AT(GameData, at_C29040, at_C29040, 0x29040);
GAME_FIELD_AT(GameData, at_C2CE5E, at_C2CE5E, 0x2CE5E);
GAME_FIELD_AT(GameData, frame_plane_images, frame_plane_images, 0x30752);
GAME_FIELD_AT(GameData, panel_image, panel_image, 0x309A2);
GAME_FIELD_AT(GameData, mode_masks, mode_masks, 0x30D22);
GAME_FIELD_AT(GameData, key_table, key_table, 0x331CE);
GAME_FIELD_AT(GameData, hud_frame_colours, hud_frame_colours, 0x34578);
GAME_FIELD_AT(GameData, small_glyphs, small_glyphs, 0x3D790);
GAME_FIELD_AT(GameData, small_glyph_rows, small_glyph_rows, 0x3D810);
GAME_FIELD_AT(GameData, arctan_table, arctan_table, 0x3DB00);
GAME_FIELD_AT(GameData, matrix_angle_table_fine, matrix_angle_table_fine, 0x3DD92);
GAME_FIELD_AT(GameData, sine_table, sine_table, 0x3E5E8);
GAME_FIELD_AT(GameData, menu_selector_directory, menu_selector_directory, 0x3EDE6);
GAME_FIELD_AT(GameData, menu_selector_texts, menu_selector_texts, 0x3EE30);
GAME_FIELD_AT(GameData, challenge_text, challenge_text, 0x3EFD5);
GAME_FIELD_AT(GameData, challenge_text_218, challenge_text_218, 0x3F1ED);
GAME_FIELD_AT(GameData, date_text, date_text, 0x3FD96);
GAME_FIELD_AT(GameData, at_C309E2, at_C309E2, 0x309E2);
GAME_FIELD_AT(GameData, at_C309EC, at_C309EC, 0x309EC);
GAME_FIELD_AT(GameData, message_directory, message_directory, 0x3ED0A);
GAME_FIELD_AT(GameData, panel_plane_images, panel_plane_images, 0x309A6);
GAME_FIELD_AT(GameData, matrix_side_alt_targets, matrix_side_alt_targets, 0x3D70C);
GAME_FIELD_AT(GameData, depth_table, depth_table, 0x41130);
GAME_FIELD_AT(GameData, scene_pose_table, scene_pose_table, 0x42A02);
GAME_FIELD_AT(GameData, fa18_map_packet_packet_runtime_base_1c4, fa18_map_packet_packet_runtime_base_1c4, 0x42E6C);
GAME_FIELD_AT(GameData, var_C45658, var_C45658, 0x45658);
GAME_FIELD_AT(GameData, fixed_altitude, fixed_altitude, 0x4565C);
GAME_FIELD_AT(GameData, long_table, long_table, 0x45660);
GAME_FIELD_AT(GameData, context_map_middle_cache, context_map_middle_cache, 0x45664);
GAME_FIELD_AT(GameData, master_volume_target, master_volume_target, 0x45668);
GAME_FIELD_AT(GameData, draw_page, draw_page, 0x4566C);
GAME_FIELD_AT(GameData, page0_plane_table, page0_plane_table, 0x4566E);
GAME_FIELD_AT(GameData, page_plane_table, page_plane_table, 0x456B6);
GAME_FIELD_AT(GameData, page_pointer_table, page_pointer_table, 0x456BA);
GAME_FIELD_AT(GameData, render_buffers_a, render_buffers_a, 0x456BE);
GAME_FIELD_AT(GameData, render_buffers_b, render_buffers_b, 0x456D2);
GAME_FIELD_AT(GameData, line_style, u56E6.line_style, 0x456E6);
GAME_FIELD_AT(GameData, line_style_word, u56E6.s56E6.u56E6.line_style_word, 0x456E6);
GAME_FIELD_AT(GameData, line_planes, u56E6.s56E6.u56E6.s56E6.line_planes, 0x456E7);
GAME_FIELD_AT(GameData, line_colour, u56E6.s56E6.u56E8.line_colour, 0x456E8);
GAME_FIELD_AT(GameData, line_colour_01, u56E6.s56E6.u56E8.s56E8.line_colour_01, 0x456E9);
GAME_FIELD_AT(GameData, poly_complement, u56EA.poly_complement, 0x456EA);
GAME_FIELD_AT(GameData, poly_complement_word, u56EA.s56EA.u56EA.poly_complement_word, 0x456EA);
GAME_FIELD_AT(GameData, point_xor_planes, u56EA.s56EA.u56EA.s56EA.point_xor_planes, 0x456EB);
GAME_FIELD_AT(GameData, poly_mask_blit, u56EA.s56EA.poly_mask_blit, 0x456EC);
GAME_FIELD_AT(GameData, work_x, work_x, 0x456EE);
GAME_FIELD_AT(GameData, work_y, work_y, 0x456F2);
GAME_FIELD_AT(GameData, work_z, work_z, 0x456F6);
GAME_FIELD_AT(GameData, reference_18, reference_18, 0x456FA);
GAME_FIELD_AT(GameData, message_live_cursor_04, message_live_cursor_04, 0x45702);
GAME_FIELD_AT(GameData, message_live_cursor_08, message_live_cursor_08, 0x45706);
GAME_FIELD_AT(GameData, post_input_record_list, post_input_record_list, 0x4573A);
GAME_FIELD_AT(GameData, message_timer, message_timer, 0x4573E);
GAME_FIELD_AT(GameData, message_delay, message_delay, 0x45744);
GAME_FIELD_AT(GameData, message_queue, u574A.message_queue, 0x4574A);
GAME_FIELD_AT(GameData, message_queue_word, u574A.s574A.message_queue_word, 0x4574A);
GAME_FIELD_AT(GameData, message_queue_02, u574A.s574A.message_queue_02, 0x4574C);
GAME_FIELD_AT(GameData, message_queue_28, u574A.words[20], 0x45772);
GAME_FIELD_AT(GameData, input_ticks, input_ticks, 0x45774);
GAME_FIELD_AT(GameData, control_accumulator_companion, control_accumulator_companion, 0x4577C);
GAME_FIELD_AT(GameData, input_state_word, input_state_word, 0x4577E);
GAME_FIELD_AT(GameData, input_state_mirror, input_state_mirror, 0x45780);
GAME_FIELD_AT(GameData, scene_dispatch_gate, scene_dispatch_gate, 0x45782);
GAME_FIELD_AT(GameData, record_updates_on, record_updates_on, 0x45784);
GAME_FIELD_AT(GameData, context_select, context_select, 0x45785);
GAME_FIELD_AT(GameData, attitude_latch, attitude_latch, 0x45786);
GAME_FIELD_AT(GameData, command_mode_gate, command_mode_gate, 0x45787);
GAME_FIELD_AT(GameData, context_aux, context_aux, 0x45788);
GAME_FIELD_AT(GameData, record_view_flag, record_view_flag, 0x4578A);
GAME_FIELD_AT(GameData, menu_context_flag_02, menu_context_flag_02, 0x4578E);
GAME_FIELD_AT(GameData, menu_context_flag_03, menu_context_flag_03, 0x4578F);
GAME_FIELD_AT(GameData, schedule_blocked, schedule_blocked, 0x45790);
GAME_FIELD_AT(GameData, command_enable_gate, command_enable_gate, 0x45791);
GAME_FIELD_AT(GameData, menu_table_action, menu_table_action, 0x45792);
GAME_FIELD_AT(GameData, text_always, text_always, 0x45793);
GAME_FIELD_AT(GameData, post_input_aux, post_input_aux, 0x45795);
GAME_FIELD_AT(GameData, mode_messages_off, mode_messages_off, 0x45796);
GAME_FIELD_AT(GameData, fire_alert_countdown, fire_alert_countdown, 0x45797);
GAME_FIELD_AT(GameData, player_phase, player_phase, 0x45798);
GAME_FIELD_AT(GameData, player_phase_01, player_phase_01, 0x45799);
GAME_FIELD_AT(GameData, command_status_byte, command_status_byte, 0x4579A);
GAME_FIELD_AT(GameData, command_status_byte_02, command_status_byte_02, 0x4579C);
GAME_FIELD_AT(GameData, command_status_byte_03, command_status_byte_03, 0x4579D);
GAME_FIELD_AT(GameData, command_status_byte_04, command_status_byte_04, 0x4579E);
GAME_FIELD_AT(GameData, command_status_byte_05, command_status_byte_05, 0x4579F);
GAME_FIELD_AT(GameData, scene_root_ready, scene_root_ready, 0x457A0);
GAME_FIELD_AT(GameData, post_input_expired, post_input_expired, 0x457A1);
GAME_FIELD_AT(GameData, keep_line_style, keep_line_style, 0x457A2);
GAME_FIELD_AT(GameData, key_taken, key_taken, 0x457A3);
GAME_FIELD_AT(GameData, fixed_readouts, fixed_readouts, 0x457A4);
GAME_FIELD_AT(GameData, sort_lists_on, sort_lists_on, 0x457A5);
GAME_FIELD_AT(GameData, track_started, track_started, 0x457A6);
GAME_FIELD_AT(GameData, view_mode, view_mode, 0x457A7);
GAME_FIELD_AT(GameData, view_mode_auxiliary, view_mode_auxiliary, 0x457A8);
GAME_FIELD_AT(GameData, view_mode_companion, view_mode_companion, 0x457A9);
GAME_FIELD_AT(GameData, bar_e_flag, bar_e_flag, 0x457AB);
GAME_FIELD_AT(GameData, target_enabled, target_enabled, 0x457AC);
GAME_FIELD_AT(GameData, pause_a, pause_a, 0x457AD);
GAME_FIELD_AT(GameData, post_input_event, post_input_event, 0x457AE);
GAME_FIELD_AT(GameData, post_input_event_01, post_input_event_01, 0x457AF);
GAME_FIELD_AT(GameData, update_map_override, update_map_override, 0x457B0);
GAME_FIELD_AT(GameData, matrix_route_selector, matrix_route_selector, 0x457B1);
GAME_FIELD_AT(GameData, update_tail_condition, update_tail_condition, 0x457B2);
GAME_FIELD_AT(GameData, update_tail_condition_01, update_tail_condition_01, 0x457B3);
GAME_FIELD_AT(GameData, context_started, context_started, 0x457B4);
GAME_FIELD_AT(GameData, context_smooth, context_smooth, 0x457B5);
GAME_FIELD_AT(GameData, origin_adjustment_mode, origin_adjustment_mode, 0x457B6);
GAME_FIELD_AT(GameData, fire_record_pending, fire_record_pending, 0x457B7);
GAME_FIELD_AT(GameData, fire_record_pending_01, fire_record_pending_01, 0x457B8);
GAME_FIELD_AT(GameData, command_next_target_flag, command_next_target_flag, 0x457B9);
GAME_FIELD_AT(GameData, space_command_latch, space_command_latch, 0x457BA);
GAME_FIELD_AT(GameData, space_command_latch_01, space_command_latch_01, 0x457BB);
GAME_FIELD_AT(GameData, pair_override, pair_override, 0x457BC);
GAME_FIELD_AT(GameData, pair_override_01, pair_override_01, 0x457BD);
GAME_FIELD_AT(GameData, schedule_saved_view, schedule_saved_view, 0x457BE);
GAME_FIELD_AT(GameData, redraw_keep_state, redraw_keep_state, 0x457C0);
GAME_FIELD_AT(GameData, tick_clock, tick_clock, 0x457C1);
GAME_FIELD_AT(GameData, message_state_b, message_state_b, 0x457C3);
GAME_FIELD_AT(GameData, mode_table_changed, mode_table_changed, 0x457C5);
GAME_FIELD_AT(GameData, message_state_a, message_state_a, 0x457C6);
GAME_FIELD_AT(GameData, challenge, challenge, 0x457C7);
GAME_FIELD_AT(GameData, expected_code, expected_code, 0x457CB);
GAME_FIELD_AT(GameData, command_return_state, command_return_state, 0x457D3);
GAME_FIELD_AT(GameData, command_return_state_01, command_return_state_01, 0x457D4);
GAME_FIELD_AT(GameData, command_event_counter, command_event_counter, 0x457D5);
GAME_FIELD_AT(GameData, fifth_buffer_used, fifth_buffer_used, 0x457D6);
GAME_FIELD_AT(GameData, volume_fading, volume_fading, 0x457D7);
GAME_FIELD_AT(GameData, player_ready, player_ready, 0x457D8);
GAME_FIELD_AT(GameData, context_readouts, context_readouts, 0x457D9);
GAME_FIELD_AT(GameData, message_flags, message_flags, 0x457DC);
GAME_FIELD_AT(GameData, zoom_flags, zoom_flags, 0x457DD);
GAME_FIELD_AT(GameData, message_ready, message_ready, 0x457DE);
GAME_FIELD_AT(GameData, message_state_c, message_state_c, 0x457E0);
GAME_FIELD_AT(GameData, key_raw, key_raw, 0x457E1);
GAME_FIELD_AT(GameData, key_translated, key_translated, 0x457EB);
GAME_FIELD_AT(GameData, message_buffer_space, message_buffer_space, 0x457F5);
GAME_FIELD_AT(GameData, key_translated_write, key_translated_write, 0x457F6);
GAME_FIELD_AT(GameData, key_write, key_write, 0x457F7);
GAME_FIELD_AT(GameData, message_event_cursor, message_event_cursor, 0x457F8);
GAME_FIELD_AT(GameData, key_count, key_count, 0x457F9);
GAME_FIELD_AT(GameData, text_line, text_line, 0x457FA);
GAME_FIELD_AT(GameData, message_line, message_line, 0x4580A);
GAME_FIELD_AT(GameData, sequence_phase, sequence_phase, 0x4582A);
GAME_FIELD_AT(GameData, sequence_flag, sequence_flag, 0x4582B);
GAME_FIELD_AT(GameData, sequence_step, sequence_step, 0x4582C);
GAME_FIELD_AT(GameData, external_input_latch, external_input_latch, 0x4582D);
GAME_FIELD_AT(GameData, stick_y, stick_y, 0x4582E);
GAME_FIELD_AT(GameData, command_trim_input, command_trim_input, 0x4582F);
GAME_FIELD_AT(GameData, stick_x, stick_x, 0x45830);
GAME_FIELD_AT(GameData, stick_y_held, stick_y_held, 0x45831);
GAME_FIELD_AT(GameData, stick_x_held, stick_x_held, 0x45832);
GAME_FIELD_AT(GameData, context_publish_return_mode, context_publish_return_mode, 0x45833);
GAME_FIELD_AT(GameData, menu_context_saved_select_01, menu_context_saved_select_01, 0x45835);
GAME_FIELD_AT(GameData, redraw_first, redraw_first, 0x45836);
GAME_FIELD_AT(GameData, gauge_refresh, gauge_refresh, 0x45837);
GAME_FIELD_AT(GameData, postflight_prefix_gate, postflight_prefix_gate, 0x45838);
GAME_FIELD_AT(GameData, scale_redraws, scale_redraws, 0x4583B);
GAME_FIELD_AT(GameData, info_redraws, info_redraws, 0x4583C);
GAME_FIELD_AT(GameData, display_update, display_update, 0x4583D);
GAME_FIELD_AT(GameData, grid_z_redraws, grid_z_redraws, 0x45839);
GAME_FIELD_AT(GameData, grid_x_redraws, grid_x_redraws, 0x4583A);
GAME_FIELD_AT(GameData, grid_z_shown, grid_z_shown, 0x4595C);
GAME_FIELD_AT(GameData, grid_x_shown, grid_x_shown, 0x4595E);
GAME_FIELD_AT(GameData, record_action_inactive, record_action_inactive, 0x45789);
GAME_FIELD_AT(GameData, magnitude_alert_latch, magnitude_alert_latch, 0x45888);
GAME_FIELD_AT(GameData, menu_context_flag, menu_context_flag, 0x4578C);
GAME_FIELD_AT(GameData, bar_redraws_a, bar_redraws_a, 0x4583E);
GAME_FIELD_AT(GameData, bar_redraws_b, bar_redraws_b, 0x4583F);
GAME_FIELD_AT(GameData, bar_redraws_c, bar_redraws_c, 0x45840);
GAME_FIELD_AT(GameData, bar_redraws_e, bar_redraws_e, 0x45842);
GAME_FIELD_AT(GameData, stores_redraws, stores_redraws, 0x45843);
GAME_FIELD_AT(GameData, weapon_redraws, weapon_redraws, 0x45844);
GAME_FIELD_AT(GameData, bar_redraws_d, bar_redraws_d, 0x45845);
GAME_FIELD_AT(GameData, bar_redraws_f, bar_redraws_f, 0x45846);
GAME_FIELD_AT(GameData, script_count, script_count, 0x45847);
GAME_FIELD_AT(GameData, scene_pose_entry, scene_pose_entry, 0x45848);
GAME_FIELD_AT(GameData, postflight_failure_input, postflight_failure_input, 0x45849);
GAME_FIELD_AT(GameData, recorder_mode, recorder_mode, 0x4584B);
GAME_FIELD_AT(GameData, mission_level_a, mission_level_a, 0x4584C);
GAME_FIELD_AT(GameData, mission_level_b, mission_level_b, 0x4584D);
GAME_FIELD_AT(GameData, command_chaff_timer, command_chaff_timer, 0x4584E);
GAME_FIELD_AT(GameData, command_flare_timer, command_flare_timer, 0x4584F);
GAME_FIELD_AT(GameData, condition_byte_a, condition_byte_a, 0x45850);
GAME_FIELD_AT(GameData, selector_b, selector_b, 0x45851);
GAME_FIELD_AT(GameData, view_octant, view_octant, 0x45854);
GAME_FIELD_AT(GameData, view_octant_01, view_octant_01, 0x45855);
GAME_FIELD_AT(GameData, derived_root, derived_root, 0x45856);
GAME_FIELD_AT(GameData, menu_transition_flag, menu_transition_flag, 0x45857);
GAME_FIELD_AT(GameData, update_mask, update_mask, 0x45858);
GAME_FIELD_AT(GameData, refresh_prepared, refresh_prepared, 0x45859);
GAME_FIELD_AT(GameData, item_flags, item_flags, 0x4585A);
GAME_FIELD_AT(GameData, header_byte, header_byte, 0x4585B);
GAME_FIELD_AT(GameData, sort_list_count, sort_list_count, 0x4585C);
GAME_FIELD_AT(GameData, sort_list_next, sort_list_next, 0x4585D);
GAME_FIELD_AT(GameData, emitted_count, emitted_count, 0x4585E);
GAME_FIELD_AT(GameData, reverse_count, reverse_count, 0x4585F);
GAME_FIELD_AT(GameData, message_kind, message_kind, 0x45860);
GAME_FIELD_AT(GameData, message_redraws, message_redraws, 0x45861);
GAME_FIELD_AT(GameData, message_flags_5862, message_flags_5862, 0x45862);
GAME_FIELD_AT(GameData, message_sound, message_sound, 0x45863);
GAME_FIELD_AT(GameData, cell_checks, cell_checks, 0x45864);
GAME_FIELD_AT(GameData, refresh_alternate, refresh_alternate, 0x45865);
GAME_FIELD_AT(GameData, retain_context, retain_context, 0x45866);
GAME_FIELD_AT(GameData, retain_context_01, retain_context_01, 0x45867);
GAME_FIELD_AT(GameData, selection_active, selection_active, 0x45868);
GAME_FIELD_AT(GameData, selection_active_01, selection_active_01, 0x45869);
GAME_FIELD_AT(GameData, selection_active_02, selection_active_02, 0x4586A);
GAME_FIELD_AT(GameData, attitude_band, attitude_band, 0x4586B);
GAME_FIELD_AT(GameData, attitude_near, attitude_near, 0x4586C);
GAME_FIELD_AT(GameData, postflight_prefix_bits, postflight_prefix_bits, 0x4586D);
GAME_FIELD_AT(GameData, threat_events, threat_events, 0x4586E);
GAME_FIELD_AT(GameData, player_flags_f, player_flags_f, 0x4586F);
GAME_FIELD_AT(GameData, function_key_level, function_key_level, 0x45870);
GAME_FIELD_AT(GameData, message_state_d, message_state_d, 0x45871);
GAME_FIELD_AT(GameData, key_state, key_state, 0x45878);
GAME_FIELD_AT(GameData, key_state_01, key_state_01, 0x45879);
GAME_FIELD_AT(GameData, key_state_02, key_state_02, 0x4587A);
GAME_FIELD_AT(GameData, postflight_prefix_tick, postflight_prefix_tick, 0x45883);
GAME_FIELD_AT(GameData, zoom_readout_flags, zoom_readout_flags, 0x45884);
GAME_FIELD_AT(GameData, command_gear_message, command_gear_message, 0x45885);
GAME_FIELD_AT(GameData, info_request, info_request, 0x45886);
GAME_FIELD_AT(GameData, info_delay, info_delay, 0x45887);
GAME_FIELD_AT(GameData, player_flags_e, player_flags_e, 0x45889);
GAME_FIELD_AT(GameData, tone_mute, tone_mute, 0x4588A);
GAME_FIELD_AT(GameData, mission_flags_a, mission_flags_a, 0x4588B);
GAME_FIELD_AT(GameData, mission_flags_b, mission_flags_b, 0x4588C);
GAME_FIELD_AT(GameData, postflight_reset_remaining, postflight_reset_remaining, 0x45897);
GAME_FIELD_AT(GameData, attempts_left, attempts_left, 0x45898);
GAME_FIELD_AT(GameData, player_flags_a, player_flags_a, 0x45899);
GAME_FIELD_AT(GameData, player_flags_b, player_flags_b, 0x4589A);
GAME_FIELD_AT(GameData, condition_met_a, condition_met_a, 0x4589B);
GAME_FIELD_AT(GameData, condition_met_b, condition_met_b, 0x4589C);
GAME_FIELD_AT(GameData, condition_met_b_01, condition_met_b_01, 0x4589D);
GAME_FIELD_AT(GameData, display_selection_flag, display_selection_flag, 0x4589E);
GAME_FIELD_AT(GameData, display_selection_flag_01, display_selection_flag_01, 0x4589F);
GAME_FIELD_AT(GameData, viewport_mode, viewport_mode, 0x458A0);
GAME_FIELD_AT(GameData, viewport_target, viewport_target, 0x458A1);
GAME_FIELD_AT(GameData, viewport_countdown, viewport_countdown, 0x458A3);
GAME_FIELD_AT(GameData, table_clear_mode, table_clear_mode, 0x458A4);
GAME_FIELD_AT(GameData, origin_detail_counter, origin_detail_counter, 0x458A5);
GAME_FIELD_AT(GameData, mode_select, mode_select, 0x458A6);
GAME_FIELD_AT(GameData, scene_dispatch_limit, scene_dispatch_limit, 0x458A7);
GAME_FIELD_AT(GameData, scene_dispatch_limit_previous, scene_dispatch_limit_previous, 0x458A8);
GAME_FIELD_AT(GameData, scene_dispatch_created, scene_dispatch_created, 0x458A9);
GAME_FIELD_AT(GameData, scene_dispatch_admitted, scene_dispatch_admitted, 0x458AA);
GAME_FIELD_AT(GameData, scene_dispatch_aux, scene_dispatch_aux, 0x458AB);
GAME_FIELD_AT(GameData, context_request, context_request, 0x458AC);
GAME_FIELD_AT(GameData, context_gate, context_gate, 0x458AD);
GAME_FIELD_AT(GameData, context_state, context_state, 0x458AE);
GAME_FIELD_AT(GameData, origin_auxiliary_flag, origin_auxiliary_flag, 0x458AF);
GAME_FIELD_AT(GameData, fire_state, fire_state, 0x458B0);
GAME_FIELD_AT(GameData, player_flags_d, player_flags_d, 0x458B1);
GAME_FIELD_AT(GameData, view_side, view_side, 0x458B2);
GAME_FIELD_AT(GameData, player_flags_c, player_flags_c, 0x458B3);
GAME_FIELD_AT(GameData, shoot_cue, shoot_cue, 0x458B4);
GAME_FIELD_AT(GameData, player_flags_g, player_flags_g, 0x458B5);
GAME_FIELD_AT(GameData, position_valid, position_valid, 0x458BB);
GAME_FIELD_AT(GameData, record_rate, record_rate, 0x458BC);
GAME_FIELD_AT(GameData, visit_clock, visit_clock, 0x458BD);
GAME_FIELD_AT(GameData, visit_clock_01, visit_clock_01, 0x458BE);
GAME_FIELD_AT(GameData, phase_word, phase_word, 0x458C0);
GAME_FIELD_AT(GameData, mission_counter, mission_counter, 0x458C2);
GAME_FIELD_AT(GameData, compass_tape, compass_tape, 0x458C4);
GAME_FIELD_AT(GameData, command_word, command_word, 0x458C6);
GAME_FIELD_AT(GameData, crash_flags, crash_flags, 0x458C8);
GAME_FIELD_AT(GameData, status_ca, status_ca, 0x458CA);
GAME_FIELD_AT(GameData, cockpit_flags, u58CC.cockpit_flags, 0x458CC);
GAME_FIELD_AT(GameData, cockpit_flags_byte, u58CC.s58CC.cockpit_flags_byte, 0x458CC);
GAME_FIELD_AT(GameData, schedule_status, u58CC.s58CC.schedule_status, 0x458CD);
GAME_FIELD_AT(GameData, message_state, message_state, 0x458CE);
GAME_FIELD_AT(GameData, render_flags_58D0, render_flags_58D0, 0x458D0);
GAME_FIELD_AT(GameData, update_display_flags, update_display_flags, 0x458D2);
GAME_FIELD_AT(GameData, posted_flags, posted_flags, 0x458D6);
GAME_FIELD_AT(GameData, redraw_state_word, redraw_state_word, 0x458D8);
GAME_FIELD_AT(GameData, stream_skip, u58DA.stream_skip, 0x458DA);
GAME_FIELD_AT(GameData, display_force, u58DA.s58DA.display_force, 0x458DB);
GAME_FIELD_AT(GameData, target_record, target_record, 0x458DC);
GAME_FIELD_AT(GameData, view_record, view_record, 0x458DE);
GAME_FIELD_AT(GameData, readout_maximum, readout_maximum, 0x458E0);
GAME_FIELD_AT(GameData, clip_errors, clip_errors, 0x458EC);
GAME_FIELD_AT(GameData, matrix_side_response, matrix_side_response, 0x458F0);
GAME_FIELD_AT(GameData, gauge_source, gauge_source, 0x458F6);
GAME_FIELD_AT(GameData, speed_shown, speed_shown, 0x458F8);
GAME_FIELD_AT(GameData, byte_2b_shown, byte_2b_shown, 0x458FC);
GAME_FIELD_AT(GameData, altitude_shown, altitude_shown, 0x45900);
GAME_FIELD_AT(GameData, menu_time_pending, menu_time_pending, 0x45904);
GAME_FIELD_AT(GameData, menu_time_total, menu_time_total, 0x45908);
GAME_FIELD_AT(GameData, menu_time_optional, menu_time_optional, 0x4590C);
GAME_FIELD_AT(GameData, tick_fixed_offset, tick_fixed_offset, 0x45910);
GAME_FIELD_AT(GameData, menu_time_saved, menu_time_saved, 0x45914);
GAME_FIELD_AT(GameData, redraw_state_long, redraw_state_long, 0x45918);
GAME_FIELD_AT(GameData, menu_table_status, menu_table_status, 0x45928);
GAME_FIELD_AT(GameData, origin_angle_history, origin_angle_history, 0x4592A);
GAME_FIELD_AT(GameData, recorder_count, recorder_count, 0x4592C);
GAME_FIELD_AT(GameData, playback_count, playback_count, 0x45930);
GAME_FIELD_AT(GameData, extra, extra, 0x45932);
GAME_FIELD_AT(GameData, selection_marker, u593A.selection_marker, 0x4593A);
GAME_FIELD_AT(GameData, selection_marker_word, u593A.s593A.selection_marker_word, 0x4593A);
GAME_FIELD_AT(GameData, selection_marker_02, u593A.s593A.selection_marker_02, 0x4593C);
GAME_FIELD_AT(GameData, load_trim, load_trim, 0x45946);
GAME_FIELD_AT(GameData, condition_key_a, condition_key_a, 0x45948);
GAME_FIELD_AT(GameData, condition_key_b, condition_key_b, 0x4594A);
GAME_FIELD_AT(GameData, grid_origin_x, grid_origin_x, 0x4594C);
GAME_FIELD_AT(GameData, grid_origin_z, grid_origin_z, 0x4594E);
GAME_FIELD_AT(GameData, stick_raw, stick_raw, 0x45950);
GAME_FIELD_AT(GameData, message_colour, message_colour, 0x45952);
GAME_FIELD_AT(GameData, current_colour, u5954.current_colour, 0x45954);
GAME_FIELD_AT(GameData, current_colour_01, u5954.s5954.current_colour_01, 0x45955);
GAME_FIELD_AT(GameData, poly_plane_bits, u5956.poly_plane_bits, 0x45956);
GAME_FIELD_AT(GameData, poly_plane_bits_01, u5956.s5956.poly_plane_bits_01, 0x45957);
GAME_FIELD_AT(GameData, poly_mask_end, poly_mask_end, 0x45960);
GAME_FIELD_AT(GameData, poly_mask_source, poly_mask_source, 0x45964);
GAME_FIELD_AT(GameData, poly_plane_offset, poly_plane_offset, 0x45968);
GAME_FIELD_AT(GameData, poly_blit_size, poly_blit_size, 0x4596E);
GAME_FIELD_AT(GameData, poly_edges_left, poly_edges_left, 0x45970);
GAME_FIELD_AT(GameData, poly_min_x, poly_min_x, 0x4597C);
GAME_FIELD_AT(GameData, poly_max_x, poly_max_x, 0x4597E);
GAME_FIELD_AT(GameData, poly_min_y, poly_min_y, 0x45980);
GAME_FIELD_AT(GameData, poly_max_y, poly_max_y, 0x45982);
GAME_FIELD_AT(GameData, line_last_row, line_last_row, 0x45984);
GAME_FIELD_AT(GameData, span_origin, span_origin, 0x45986);
GAME_FIELD_AT(GameData, span_origin_y, span_origin_y, 0x45988);
GAME_FIELD_AT(GameData, hud_centre_x, hud_centre_x, 0x4598C);
GAME_FIELD_AT(GameData, record_word_a, record_word_a, 0x45996);
GAME_FIELD_AT(GameData, record_word_b, record_word_b, 0x45998);
GAME_FIELD_AT(GameData, event_flag_byte_byte, u599A.event_flag_byte_byte, 0x4599A);
GAME_FIELD_AT(GameData, pending_command_word_b_byte, u599C.pending_command_word_b_byte, 0x4599C);
GAME_FIELD_AT(GameData, error_code, error_code, 0x4599E);
GAME_FIELD_AT(GameData, compass_degrees, compass_degrees, 0x459A0);
GAME_FIELD_AT(GameData, tape_shown, tape_shown, 0x459A2);
GAME_FIELD_AT(GameData, gauge_shown, gauge_shown, 0x459A4);
GAME_FIELD_AT(GameData, gauge_shown_02, gauge_shown_02, 0x459A6);
GAME_FIELD_AT(GameData, gauge_shown_04, gauge_shown_04, 0x459A8);
GAME_FIELD_AT(GameData, hud_line_index, hud_line_index, 0x459AA);
GAME_FIELD_AT(GameData, primary_offset, primary_offset, 0x459AC);
GAME_FIELD_AT(GameData, alternate_offset, alternate_offset, 0x459AE);
GAME_FIELD_AT(GameData, alternate_offset_59B0, alternate_offset_59B0, 0x459B0);
GAME_FIELD_AT(GameData, comparison, comparison, 0x459B2);
GAME_FIELD_AT(GameData, stream_mode, u59B4.stream_mode, 0x459B4);
GAME_FIELD_AT(GameData, stream_mode_01, u59B4.s59B4.stream_mode_01, 0x459B5);
GAME_FIELD_AT(GameData, script_record, script_record, 0x459B6);
GAME_FIELD_AT(GameData, script_record_02, script_record_02, 0x459B8);
GAME_FIELD_AT(GameData, origin_selected_offset, origin_selected_offset, 0x459BA);
GAME_FIELD_AT(GameData, cell_packet, u59BC.cell_packet, 0x459BC);
GAME_FIELD_AT(GameData, cell_packet_word, u59BC.cell_packet_word, 0x459BC);
GAME_FIELD_AT(GameData, selected_record, selected_record, 0x459C0);
GAME_FIELD_AT(GameData, context_record, context_record, 0x459C2);
GAME_FIELD_AT(GameData, info_page, info_page, 0x459C4);
GAME_FIELD_AT(GameData, last_placement, last_placement, 0x459C6);
GAME_FIELD_AT(GameData, list_write, list_write, 0x459CA);
GAME_FIELD_AT(GameData, list_end, list_end, 0x45A2E);
GAME_FIELD_AT(GameData, bound_record, bound_record, 0x45A32);
GAME_FIELD_AT(GameData, control_stream, control_stream, 0x45A36);
GAME_FIELD_AT(GameData, aux, aux, 0x45A3A);
GAME_FIELD_AT(GameData, matrix_row_scales, matrix_row_scales, 0x45A3E);
GAME_FIELD_AT(GameData, matrix_row_scales_02, matrix_row_scales_02, 0x45A40);
GAME_FIELD_AT(GameData, zoom_scale, zoom_scale, 0x45A42);
GAME_FIELD_AT(GameData, control_vector, control_vector, 0x45A52);
GAME_FIELD_AT(GameData, control_vector_0c, control_vector_0c, 0x45A5E);
GAME_FIELD_AT(GameData, tracked_view, tracked_view, 0x45A60);
GAME_FIELD_AT(GameData, position_bias_08, position_bias_08, 0x45A6E);
GAME_FIELD_AT(GameData, projection_y, projection_y, 0x45A78);
GAME_FIELD_AT(GameData, attitude_a, u5A88.attitude_a, 0x45A88);
GAME_FIELD_AT(GameData, display_mode_zero_threshold, u5A88.s5A88.display_mode_zero_threshold, 0x45A8A);
GAME_FIELD_AT(GameData, heading_angle, u5A88.v.u5A8C.heading_angle, 0x45A8C);
GAME_FIELD_AT(GameData, heading_angle_02, u5A88.v.u5A8C.s5A8C.heading_angle_02, 0x45A8E);
GAME_FIELD_AT(GameData, attitude_b, u5A88.v.u5A90.attitude_b, 0x45A90);
GAME_FIELD_AT(GameData, display_selection_threshold, u5A88.v.u5A90.s5A90.display_selection_threshold, 0x45A92);
GAME_FIELD_AT(GameData, view_pan, view_pan, 0x45A94);
GAME_FIELD_AT(GameData, view_rotate, view_rotate, 0x45A96);
GAME_FIELD_AT(GameData, view_rotate_0a, view_rotate_0a, 0x45AA0);
GAME_FIELD_AT(GameData, view_rotate_0c, view_rotate_0c, 0x45AA2);
GAME_FIELD_AT(GameData, view_rotate_0e, view_rotate_0e, 0x45AA4);
GAME_FIELD_AT(GameData, view_depth, view_depth, 0x45AB6);
GAME_FIELD_AT(GameData, bound_shift, bound_shift, 0x45AB8);
GAME_FIELD_AT(GameData, distance_gate, distance_gate, 0x45ABA);
GAME_FIELD_AT(GameData, tracked_pitch, tracked_pitch, 0x45AC0);
GAME_FIELD_AT(GameData, tracked_heading, tracked_heading, 0x45AC2);
GAME_FIELD_AT(GameData, divide_numerator, divide_numerator, 0x45ACC);
GAME_FIELD_AT(GameData, divide_denominator, divide_denominator, 0x45AD0);
GAME_FIELD_AT(GameData, divide_quotient, divide_quotient, 0x45AD2);
GAME_FIELD_AT(GameData, cell_timer, cell_timer, 0x45AD4);
GAME_FIELD_AT(GameData, post_input_countdown, post_input_countdown, 0x45AD6);
GAME_FIELD_AT(GameData, message_shown, message_shown, 0x45ADE);
GAME_FIELD_AT(GameData, message_code, message_code, 0x45AE0);
GAME_FIELD_AT(GameData, message_loaded, message_loaded, 0x45AE2);
GAME_FIELD_AT(GameData, message_drawn, message_drawn, 0x45AE4);
GAME_FIELD_AT(GameData, readout_value, readout_value, 0x45AE6);
GAME_FIELD_AT(GameData, readout_minimum, readout_minimum, 0x45AE8);
GAME_FIELD_AT(GameData, readout_sample, readout_sample, 0x45AF2);
GAME_FIELD_AT(GameData, sample_fraction, u5AF6.sample_fraction, 0x45AF6);
GAME_FIELD_AT(GameData, scene_dispatch_bits, u5AF6.s5AF6.u5AF8.scene_dispatch_bits, 0x45AF8);
GAME_FIELD_AT(GameData, scene_dispatch_bits_01, u5AF6.s5AF6.u5AF8.s5AF8.scene_dispatch_bits_01, 0x45AF9);
GAME_FIELD_AT(GameData, readout_source_valid, readout_source_valid, 0x45AFA);
GAME_FIELD_AT(GameData, previous_seconds, previous_seconds, 0x45B02);
GAME_FIELD_AT(GameData, readout_divisor, readout_divisor, 0x45B0A);
GAME_FIELD_AT(GameData, partial_total, partial_total, 0x45B0E);
GAME_FIELD_AT(GameData, elapsed_total, elapsed_total, 0x45B10);
GAME_FIELD_AT(GameData, notified_total, notified_total, 0x45B14);
GAME_FIELD_AT(GameData, scene_dispatch_shift_x, scene_dispatch_shift_x, 0x45B18);
GAME_FIELD_AT(GameData, scene_dispatch_shift_z, scene_dispatch_shift_z, 0x45B1A);
GAME_FIELD_AT(GameData, scene_dispatch_variant, scene_dispatch_variant, 0x45B1C);
GAME_FIELD_AT(GameData, display_value, display_value, 0x45B1E);
GAME_FIELD_AT(GameData, display_value_bcd, u5B22.display_value_bcd, 0x45B22);
GAME_FIELD_AT(GameData, display_value_bcd_byte, u5B22.s5B22.display_value_bcd_byte, 0x45B22);
GAME_FIELD_AT(GameData, display_value_bcd_02, u5B22.s5B22.u5B24.display_value_bcd_02, 0x45B24);
GAME_FIELD_AT(GameData, display_value_bcd_03, u5B22.s5B22.u5B24.s5B24.display_value_bcd_03, 0x45B25);
GAME_FIELD_AT(GameData, postflight_bcd_tick, postflight_bcd_tick, 0x45B26);
GAME_FIELD_AT(GameData, bound_offset_x, bound_offset_x, 0x45B2A);
GAME_FIELD_AT(GameData, shadow_offset_x, shadow_offset_x, 0x45B30);
GAME_FIELD_AT(GameData, shadow_offset_y, shadow_offset_y, 0x45B34);
GAME_FIELD_AT(GameData, shadow_offset_z, shadow_offset_z, 0x45B38);
GAME_FIELD_AT(GameData, position_level, position_level, 0x45B3C);
GAME_FIELD_AT(GameData, magnitude, magnitude, 0x45B40);
GAME_FIELD_AT(GameData, player_limit, player_limit, 0x45B42);
GAME_FIELD_AT(GameData, postflight_range_last, postflight_range_last, 0x45B44);
GAME_FIELD_AT(GameData, range_rate, range_rate, 0x45B46);
GAME_FIELD_AT(GameData, warning_causes, u5B50.warning_causes, 0x45B50);
GAME_FIELD_AT(GameData, matrix_side_status, u5B50.s5B50.matrix_side_status, 0x45B53);
GAME_FIELD_AT(GameData, event_bits, u5B54.event_bits, 0x45B54);
GAME_FIELD_AT(GameData, event_bits_02, u5B54.s5B54.event_bits_02, 0x45B56);
GAME_FIELD_AT(GameData, matrix_side_event_status, u5B54.s5B54.matrix_side_event_status, 0x45B57);
GAME_FIELD_AT(GameData, command_gear_gate, u5B58.command_gear_gate, 0x45B58);
GAME_FIELD_AT(GameData, command_gear_gate_02, u5B58.s5B58.command_gear_gate_02, 0x45B5A);
GAME_FIELD_AT(GameData, sound_flags, u5B58.s5B58.sound_flags, 0x45B5B);
GAME_FIELD_AT(GameData, matrix_side_target_x, matrix_side_target_x, 0x45B5E);
GAME_FIELD_AT(GameData, matrix_side_target_y, matrix_side_target_y, 0x45B60);
GAME_FIELD_AT(GameData, matrix_side_target_z, matrix_side_target_z, 0x45B62);
GAME_FIELD_AT(GameData, sqrt_input, sqrt_input, 0x45B64);
GAME_FIELD_AT(GameData, sqrt_result, sqrt_result, 0x45B68);
GAME_FIELD_AT(GameData, posted_time, posted_time, 0x45B74);
GAME_FIELD_AT(GameData, bound_matrix, bound_matrix, 0x45BC6);
GAME_FIELD_AT(GameData, origin_smoothed_delta, origin_smoothed_delta, 0x45C4A);
GAME_FIELD_AT(GameData, origin_auxiliary_delta, origin_auxiliary_delta, 0x45C4E);
GAME_FIELD_AT(GameData, origin_auxiliary_delta_04, origin_auxiliary_delta_04, 0x45C52);
GAME_FIELD_AT(GameData, origin_candidate_triple, origin_candidate_triple, 0x45C56);
GAME_FIELD_AT(GameData, slot_table, slot_table, 0x45C72);
GAME_FIELD_AT(GameData, var_C46180, var_C46180, 0x46180);
GAME_FIELD_AT(GameData, list_count, list_count, 0x46182);
GAME_FIELD_AT(GameData, workspace_records, u8184.workspace_records, 0x48184);
GAME_FIELD_AT(GameData, workspace_records_word, u8184.workspace_records_word, 0x48184);
GAME_FIELD_AT(GameData, display_vertex_base, u8390.display_vertex_base, 0x48390);
GAME_FIELD_AT(GameData, display_vertex_base_byte, u8390.display_vertex_base_byte, 0x48390);
GAME_FIELD_AT(GameData, strip_points, strip_points, 0x4AD90);
GAME_FIELD_AT(GameData, strip_points_0c, strip_points_0c, 0x4AD9C);
GAME_FIELD_AT(GameData, poly_vertices, uB390.poly_vertices, 0x4B390);
GAME_FIELD_AT(GameData, poly_vertices_word, uB390.sB390.poly_vertices_word, 0x4B390);
GAME_FIELD_AT(GameData, poly_vertices_02, uB390.sB390.uB392.poly_vertices_02, 0x4B392);
GAME_FIELD_AT(GameData, poly_vertices_02_word, uB390.sB390.uB392.sB392.poly_vertices_02_word, 0x4B392);
GAME_FIELD_AT(GameData, poly_vertices_04, uB390.sB390.uB392.sB392.uB394.poly_vertices_04, 0x4B394);
GAME_FIELD_AT(GameData, poly_vertices_04_word, uB390.sB390.uB392.sB392.uB394.sB394.poly_vertices_04_word, 0x4B394);
GAME_FIELD_AT(GameData, poly_vertices_06, uB390.sB390.uB392.sB392.uB394.sB394.poly_vertices_06, 0x4B396);
GAME_FIELD_AT(GameData, display_secondary_record, display_secondary_record, 0x4B432);
GAME_FIELD_AT(GameData, display_secondary_record_02, display_secondary_record_02, 0x4B434);
GAME_FIELD_AT(GameData, clip_input, clip_input, 0x4BF90);
GAME_FIELD_AT(GameData, segment_points, segment_points, 0x4C592);
GAME_FIELD_AT(GameData, descriptor_pointers, descriptor_pointers, 0x4D790);
GAME_FIELD_AT(GameData, list_buffer, uE2BC.list_buffer, 0x4E2BC);
GAME_FIELD_AT(GameData, list_buffer_word, uE2BC.list_buffer_word, 0x4E2BC);
GAME_FIELD_AT(GameData, postflight_point_table, postflight_point_table, 0x4E71C);
GAME_FIELD_AT(GameData, postflight_point_table_28, postflight_point_table_28, 0x4E744);
GAME_FIELD_AT(GameData, depth_keys_source, uE778.depth_keys_source, 0x4E778);
GAME_FIELD_AT(GameData, depth_keys_source_word, uE778.depth_keys_source_word, 0x4E778);
GAME_FIELD_AT(GameData, depth_keys, depth_keys, 0x4E7A4);
GAME_FIELD_AT(GameData, depth_values, depth_values, 0x4E7D0);
GAME_FIELD_AT(GameData, depth_order, depth_order, 0x4E828);
GAME_FIELD_AT(GameData, crossing_counts, uE854.crossing_counts, 0x4E854);
GAME_FIELD_AT(GameData, crossing_counts_word, uE854.crossing_counts_word, 0x4E854);
GAME_FIELD_AT(GameData, clip_flags, clip_flags, 0x4E874);
GAME_FIELD_AT(GameData, clip_flags_04, clip_flags_04, 0x4E878);
GAME_FIELD_AT(GameData, cache_count, cache_count, 0x4E988);
GAME_FIELD_AT(GameData, selected_list, selected_list, 0x4E98A);
GAME_FIELD_AT(GameData, alternate_list, alternate_list, 0x4F6CA);
GAME_FIELD_AT(GameData, anchor_index, anchor_index, 0x4FD5A);
GAME_FIELD_AT(GameData, suffix_index, suffix_index, 0x4FD5C);
GAME_FIELD_AT(GameData, classified_count, classified_count, 0x4FD5E);
GAME_FIELD_AT(GameData, classified_count_42, classified_count_42, 0x4FDA0);
GAME_FIELD_AT(GameData, menu_return_word, menu_return_word, 0x4FDA2);
GAME_FIELD_AT(GameData, recorder_start, recorder_start, 0x4FDA4);
GAME_FIELD_AT(GameData, recorder_size, recorder_size, 0x4FDA8);
GAME_FIELD_AT(GameData, recorder_cursor, recorder_cursor, 0x4FDAC);
GAME_FIELD_AT(GameData, recorder_words, recorder_words, 0x4FDB0);
GAME_FIELD_AT(GameData, recorder_word_cursor, recorder_word_cursor, 0x4FDB4);
GAME_FIELD_AT(GameData, playback_words, playback_words, 0x4FDB8);
GAME_FIELD_AT(GameData, playback_bytes, playback_bytes, 0x4FDBC);
GAME_FIELD_AT(GameData, mode_file_info_pointer, mode_file_info_pointer, 0x4FDC4);
GAME_FIELD_AT(GameData, history_count, history_count, 0x4FDD0);
GAME_FIELD_AT(GameData, history_next, history_next, 0x4FDD1);
GAME_FIELD_AT(GameData, history_record, history_record, 0x4FDD2);
GAME_FIELD_AT(GameData, circle_spans_ptr, circle_spans_ptr, 0x4FE1C);
GAME_FIELD_AT(GameData, voice_table, voice_table, 0x4FE28);
GAME_FIELD_AT(GameData, voice_slots, voice_slots, 0x4FE38);
GAME_FIELD_AT(GameData, master_volume, uFF26.master_volume, 0x4FF26);
GAME_FIELD_AT(GameData, master_volume_word, uFF26.master_volume_word, 0x4FF26);
GAME_FIELD_AT(GameData, message_positions, message_positions, 0x41066);
GAME_FIELD_AT(GameData, model_data_c, model_data_c, 0x44500);
GAME_FIELD_AT(GameData, at_C45624, at_C45624, 0x45624);
GAME_FIELD_AT(GameData, at_C45834, at_C45834, 0x45834);
GAME_FIELD_AT(GameData, at_C46172, at_C46172, 0x46172);
GAME_FIELD_AT(GameData, at_C46178, at_C46178, 0x46178);
GAME_FIELD_AT(GameData, at_C40E7F, at_C40E7F, 0x40E7F);
GAME_FIELD_AT(GameData, at_C4568E, at_C4568E, 0x4568E);
GAME_FIELD_AT(GameData, message_live_cursor, message_live_cursor, 0x456FE);
GAME_FIELD_AT(GameData, message_restart_cursor, message_restart_cursor, 0x4570A);
GAME_FIELD_AT(GameData, message_wait, message_wait, 0x45746);
GAME_FIELD_AT(GameData, message_repeat, message_repeat, 0x45748);
GAME_FIELD_AT(GameData, message_pace, message_pace, 0x457DB);
GAME_FIELD_AT(GameData, message_segment_delay, message_segment_delay, 0x457DF);
GAME_FIELD_AT(GameData, at_C458D4, at_C458D4, 0x458D4);
GAME_FIELD_AT(GameData, group_list, group_list, 0x459CE);
GAME_FIELD_AT(GameData, poll_fraction, poll_fraction, 0x45AFE);
GAME_FIELD_AT(GameData, previous_fraction, previous_fraction, 0x45B06);
GAME_FIELD_AT(GameData, primary_list, primary_list, 0x4E9AA);
GAME_FIELD_AT(GameData, alternate_list_at, alternate_list_at, 0x4F03A);
GAME_FIELD_AT(GameData, at_C4FDD4, at_C4FDD4, 0x4FDD4);
GAME_FIELD_AT(GameData, var_C50412, var_C50412, 0x50412);

#endif
