#ifndef COMMON_H
#define COMMON_H

// Shared labels so nobody has to guess what a bare 0 or 1 means.
// Every cartridge's update function hands back one of these.
#define G_RUNNING 1  // still going, keep calling update every frame
#define G_FINISHED 0 // player won, main should move to the next state

#endif
