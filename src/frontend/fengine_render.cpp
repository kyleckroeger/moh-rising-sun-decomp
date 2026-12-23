// AI-assisted GR8E69 reconstruction; see docs/research/feng-packages.md.
#include "FEngine.h"
#include "ShellManager.h"

void FEngine::Render() {
    FEMatrix4 view, world;
    world.Identify();
    game->GetViewTransformation(&view);
    for (FEPackage *package = (FEPackage *)packages.head; package; package = (FEPackage *)package->next) {
        renderContextCount = 0;
        FEObjectSorter<1024> *list = &sorter;
        FEObjectListEntry *entries = sorter.entries;
        game->BeginPackageRendering(package);
        sorter.count = 0;
        for (FEObject *object = (FEObject *)package->objectList.head; object; object = (FEObject *)object->next) {
            if (object->type == 5) RenderGroup((FEGroup *)object, world, view, 0);
            else RenderObject(object, view, 0);
        }
        list->SortObjects();
        game->RenderObjectList(entries, sorter.count);
        game->EndPackageRendering(package);
    }
    unknown_5264 = executing;
}
