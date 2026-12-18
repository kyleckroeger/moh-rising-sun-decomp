// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#include "RcmpSubtitle.h"

namespace RCMP {
void VD_SUBTITLE::Init(void *newData, bool newWideText, FONT *newFont, void *shapeFile, AV_SUBTITLE_ARRAY *newArray) {
    DeleteTars();
    DeleteWrappedStrings();
    wideText = newWideText;
    data = newData;
    font = newFont;
    array = newArray;
    shapes = (ShapeTable *)shapeFile;
    CreateTars();
    CreateWrappedStrings();
}
}
