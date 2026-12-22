// AI-assisted GR8E69 reconstruction; see docs/research/feng-packages.md.
#include "FEPackageReader.h"
#include "ShellManager.h"
int FEPackageReader::ReadReferencedPackagesChunk() {
    FEChunk *chunk = FindChild(root, 0x4c62694c);
    if (!chunk) return 1;
    unsigned long *body = (unsigned long *)(chunk + 1);
    unsigned long count = FESwap(*body), *offsets = body + 1;
    FEMinList &names = package->referencedPackages;
    FENode *name;
    for (unsigned long i = 0; i < count; ++i) {
        name = new FENode;
        name->SetName((char *)body + FESwap(offsets[i]));
        names.AddNode(names.tail, name);
    }
    for (name = (FENode *)names.head; name; name = (FENode *)name->next) {
        FEPackage *library = engine->FindLibraryPackage(name->hash);
        if (!library) {
            unsigned char *allocation;
            bool release;
            int data = game->GetPackageData(name->name, &allocation, release);
            if (!data) return 0;
            library = engine->LoadPackage((const void *)data, true);
            if (release && allocation) delete[] allocation;
            if (!library) return 0;
            game->PackageWasLoaded(library);
            library->libraryUseCount = 1;
            engine->AddToLibraryList(library);
        } else ++library->libraryUseCount;
    }
    return 1;
}
