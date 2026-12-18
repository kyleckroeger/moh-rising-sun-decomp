// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#include "RcmpSubtitle.h"
#include "TARExtension.h"

namespace RCMP {
VD_SUBTITLE::VD_SUBTITLE()
    : x(0.0f), y(0.0f), scaleX(1.0f), scaleY(1.0f), data(0), font(0), shapes(0), array(0), tars(0), tarCount(0), wideText(0) {}

VD_SUBTITLE::~VD_SUBTITLE() {
    DeleteTars();
    DeleteWrappedStrings();
}

void VD_SUBTITLE::DeleteTars() {
    if (tars) {
        for (unsigned int i = 0; i < tarCount; i++) {
            if (tars[i])
                delete tars[i];
        }
        if (tars)
            delete[] tars;
        tarCount = 0;
        tars = 0;
    }
}

void VD_SUBTITLE::CreateTars() {
    if (shapes) {
        int count = shapes->count;
        tarCount = count;
        tars = new EAGL::TAR *[count];
        for (int i = 0; i < count; i++) {
            ShapeTable *table = shapes;
            const SHAPE *shape = (const SHAPE *)((char *)table + (&table->entries[i])->offset);
            tars[i] = new (EAGLInternal::EAGLMalloc(sizeof(EAGL::TAR), 0)) EAGL::TAR(shape);
        }
    }
}

void VD_SUBTITLE::DeleteWrappedStrings() {
    if (array) {
        for (unsigned int i = 0; i < array->GetNumberOfSubtitle(); i++) {
            AV_SUBTITLE *subtitle = array->GetSubtitle(i);
            if (subtitle->wrapped) {
                rcmp_sys.release(subtitle->wrapped);
                subtitle->wrapped = 0;
            }
        }
    }
}
}
