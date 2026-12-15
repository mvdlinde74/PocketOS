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
C ABI is unchanged. The legacy whole-file API retains its existing paths and permissions.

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

## Scoped application streams

C++ applications can include pocketos/app_file.h and call
pocket_os_open_file(context, relative_path, mode, file). The kernel validates
the mode, checks app read/write permissions and prefixes canonical relative
ASCII paths with appdata/<APP-ID>/. The hosted RAITH adapter forwards to
Filesystem::open; other targets return NotSupported until a backend is added.
Close/check/delete each handle before leaving an app or resetting the OS.
This scopes the new API only, not a complete security boundary: the legacy
whole-file API still allows its previous paths and native apps are trusted.
The C application ABI remains unchanged. File.h is also an exact upstream
snapshot, used for offline builds without adding a global SDK File declaration
to every PocketOS platform header.

## Active stream protection

Hosted targets pin RAITH ecade94f47cfa7d60a996b05a2577bf8e372f041.
RAITH rejects a second open or a whole-file mutation of an active stream's
path with AccessDenied. Close or destruction releases the path lease.
This preserves the existing serialization requirement; it does not add
thread synchronization. The Cardputer host acceptance also checks the exact
nine-app catalogue and FOUNTAIN's shared icon resources.
