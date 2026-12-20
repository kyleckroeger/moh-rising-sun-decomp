# Compartment instances

AI-assisted reconstruction from the pinned GR8E69 executable. Both functions
in `compartment.cpp` match with the existing `compartment_instance_storage`
compiler profile. The native objects emit only code.

| Function | Address | Matching bytes |
| --- | --- | ---: |
| `CCompartment::InitInstances` | `0x80072078` | 636 |
| `CCompartment::CInstanceModel::LoadInstDef` | `0x80072460` | 1,060 |

The compartment holds its primer header at `+0xa8` and its vector of
32-byte instance models at `+0xfc`. The header's table at `+0x34` holds a
count followed by pointers to instance definitions. A zero count exits
before reading the model table. Otherwise the initial relocation key comes
from the model count at the start of the table reached through `+0x2c`.
Each iteration appends an empty instance, loads the element at the loop
index and advances the key. The code assumes an initially empty vector.

The serializer in `CCompartment::Init(CRtcFile *)` at `0x8006d60c` processes
the two model tables as counts followed by eight-byte entries. It requests
96 bytes for each instance definition. The field names in the
[instance view](../../include/game/CompartmentInstanceData.h) are inferred.
Only the first three words of each definition matter here. They point to
its model table, provide the vector reserve count, and supply the type
read by `GetInstanceType`, respectively.

`LoadInstDef` reserves both vectors before testing the signed size of the
**first** entry. A positive size selects that blob even if the table has
other entries. With a file, the caller uses the returned relocation pointer
without checking lookup success, as in [the file loader](../Loading.md#toilet).
The instance retains the loader resource and appends each model symbol from
its dynamic loader. A nonzero texture size and non-null texture address are
both required for the per-model texture call. The final `Release` runs even
when the dynamic loader yielded no models.

[Isolated PowerPC tests](../../tests/test_compartment_instances.py) compare
the original and compiled functions for an empty table, key ordering, vector
initialization and growth, zero and negative sizes, optional relocations,
texture conditions and resource retention. Allocation and EAGL services are
stubbed. The setup test records the definition calls separately. These
checks do not load a real level or establish a complete file format.
