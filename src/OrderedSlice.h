#pragma once
// Shared x86 data contract, Civ5TurnAcceleration.dll, game thread only.
// No callbacks. No address in the record may be dereferenced by its reader.
// TA publishes a projection of the current group including the last signal.
// NSF sets the request fields, writing mode last. TA can always expire it.
typedef struct {
    unsigned size,thread,session,counter,host,n,step,pos,last,clean;
    unsigned members[2],seen[2];
    unsigned ticket,started,mode,ack;
} OrderedSliceV1;
enum { SlicePrepare=1, SliceRestart=2, SliceBudget=1000 };
