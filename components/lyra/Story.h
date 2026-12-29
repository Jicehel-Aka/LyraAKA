// Les huit chapitres racontés. Les répliques, dans les deux langues, sont dans tools/textes.py (-> Texte.h).
// Une réplique : qui parle (0-5 les héros, 6 Varek, 7 narration, 8 Garan) dans QUI, puis son texte à partir de T_RECIT.
#pragma once
#include <stdint.h>
namespace L{
enum{LY,KA,AL,MI,RO,ER,VA,NA,SO};
struct Chapter{uint8_t biome,goal,type;uint16_t seed;};
// but : 0 vaincre, 1 prendre, 2 tenir ; type de carte : 0 défilé, 1 village, 2 bois, 3 plaine, 4 forteresse
static const Chapter CHAP[8]={{0,0,255,0},{1,0,1,355},{2,1,4,407},{3,2,3,174},{4,0,0,278},{5,1,4,131},{6,0,1,595},{7,1,4,383}};
}
