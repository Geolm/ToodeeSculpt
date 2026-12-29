#ifndef __TDS__H_
#define __TDS__H_

#include <stdint.h>

#define TDS_FOURCC (0x32534446u)    // 2SDF
#define TDS_MAJOR (2)
#define TDS_MINOR (13)
#define TDS_FILE_MAXSIZE (1 << 16)

static inline bool tds_normalizion_support(uint16_t major, uint16_t minor) {return (major>=2) && (minor>=2);}

/*

File version history

2.000 : brute-force serializer of the whole primitive structure
2.001 : dependeding of the type serialize only properties needed
2.002 : normalized value (position, width, ..) between in 0 and 1, to support any final resolution
2.003 : serialize only the points needed for the shape
2.004 : enum for fillmode, introducing outline (filled + contour)
2.005 : outline width serialization
2.006 : removed outline width
2.007 : save/load palette
2.008 : drop sdf operator (add/union/subtraction/intersection) from the format
2.009 : primitive name (length prefixed), drop global alpha (always 1.0)
2.010 : drop per-shape outline fillmode (old 1 -> solid, old 2 hollow -> 1)
2.011 : editor cursor and Shift+drag roundness interaction features
2.012 : Ctrl+drag dimension editing and Shift+drag radius scaling
2.013 : multi-selection and legacy shape import filtering


*/


#endif