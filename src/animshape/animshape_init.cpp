// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#include "AnimShapeSetup.h"

void AnimShape::Init(ShapeFile &file) {
    shapeFile = &file;
    SHAPE_name(&file, 0, name);
    name[4] = 0;
    crc = HexStrToInt(name);
    frameCount = shapeFile->count;
    _STL::map<int, InitInfo>::iterator info = ms_initMap.find(crc);
    if (info != ms_initMap.end()) {
        const InitInfo &settings = info->second;
        int mode = settings.state;
        state = mode;
        frameRate = settings.frameRate;
    } else {
        state = 'L';
        frameRate = 30.0f;
    }
    updateFrame = -1;
    frame = -1.0f;
    SHAPE *first = shapeFile->Shape(0);
    compressed = (*(unsigned char *)first >> 7);
    dirty = 0;
    if (compressed) {
        // The two trailing entries are swap buffers, not animation frames.
        frameCount -= 2;
        boundShape = shapeFile->Shape(frameCount);
        pendingShape = shapeFile->Shape(frameCount + 1);
        SHAPE_depth(first);
        SHAPE_size(boundShape);
        SHAPE_size(pendingShape);
    } else {
        pendingShape = boundShape = 0;
    }
}
