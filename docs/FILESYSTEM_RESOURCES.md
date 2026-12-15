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
filesystem. Native ESP32 and Web targets retain existing storage callbacks;
resource retrieval returns null until a provider is supplied. The application
C ABI is unchanged. No general file-open or directory policy is exposed to apps
in this slice; existing app path permissions are unchanged.
