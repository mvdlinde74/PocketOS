# Files, filesystems and resources

RAITH implements the storage mechanism through the PocketOS-Contracts File and
Filesystem interfaces. PocketOS owns application storage policy and the resource
catalogue. RAITH never depends on PocketOS. ATUM boot storage remains separate.

First hosted slice: NULL, Linux and Windows pin the same RAITH and contract
revisions. Existing whole-file callbacks and app permission checks are retained.
The kernel's ManagedResources catalogue exposes the crown, fonts and boot sound
by stable system IDs, and can lazily load allowlisted binary assets through File.
The fixed cache has 16 slots and a configurable byte budget; returned pointers
cannot be evicted during provider lifetime. Existing graphics and audio callers
are not migrated yet. No arbitrary path is exposed by the resource API. Typed
external assets require a serialization format and validator before enablement.

The guest disk is still a bounded in-memory image with whole-image persistence
on each successful write; this is not physical SD streaming or an unbounded
filesystem. Native ESP32 and Web targets retain existing storage callbacks.
Built-in resources are resolved in the kernel for every target without heap
allocation; the optional platform callback is only for additional IDs. The application
C ABI is unchanged. No general file-open or directory policy is exposed to apps
in this slice; existing app path permissions are unchanged.

## Shared built-in catalogue

The four original IDs plus the 19 semantic icons are available through
PocketOSAppContext::retrieve_resource on all target builds. The entries point
to existing const descriptors, not copies of pixels, fonts or PCM data.
FOUNTAIN now uses the shared icon IDs. Built-ins take precedence over extension
providers; unknown IDs still return null if no extension resolves them.

Resource.h and ResourceManager.h are exact snapshots from Contracts commit
dfc745064b8c35850cfd7b109e4a51248aeea5d0, vendored under
src/pocketos/contracts for offline/freestanding builds. Hosted NULL acceptance
compares them byte for byte to the pinned upstream headers.

Windows PlatformIO uses the same pinned RAITH and contract revisions as the
hosted shell builds and checks the resource header snapshots (normalizing
Windows line endings).
