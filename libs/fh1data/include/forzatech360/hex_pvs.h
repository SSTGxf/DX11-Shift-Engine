// Forwarding header for the ForzaTech 360 format family (ARCH-06).
#pragma once

#include "fh1data/hex_pvs.h"

namespace fh1 {
using ::fh1data::d3d_float16_to_float;
using ::fh1data::FilenameMap;
using ::fh1data::HexCoord;
using ::fh1data::HexGrid;
using ::fh1data::parse_pvs_zone_speeds;
using ::fh1data::PvszExternalRef;
using ::fh1data::PvszLookup;
using ::fh1data::PvszLookupEntry;
using ::fh1data::PvszPlacement;
using ::fh1data::resolve_pvsz_distances;
}  // namespace fh1

namespace ft360 = fh1;
namespace forzatech360 = fh1;
