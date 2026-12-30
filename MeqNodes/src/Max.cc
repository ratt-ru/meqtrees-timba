//# Max.cc: Determine maximum of a node
//#
//# Copyright (C) 2002-2007
//# ASTRON (Netherlands Foundation for Research in Astronomy)
//# and The MeqTree Foundation
//# P.O.Box 2, 7990 AA Dwingeloo, The Netherlands, seg@astron.nl
//#
//# This program is free software; you can redistribute it and/or modify
//# it under the terms of the GNU General Public License as published by
//# the Free Software Foundation; either version 2 of the License, or
//# (at your option) any later version.
//#
//# This program is distributed in the hope that it will be useful,
//# but WITHOUT ANY WARRANTY; without even the implied warranty of
//# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//# GNU General Public License for more details.
//#
//# You should have received a copy of the GNU General Public License
//# along with this program; if not, write to the Free Software
//# Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
//#

#include <MeqNodes/Max.h>

#include <MEQ/Vells.h>
#include <limits>

using namespace Meq::VellsMath;

namespace Meq {    

Max::Max ()
{
  allowMissingData();
}
  
  
//##ModelId=400E53550246
Vells Max::evaluate (const Request&,const LoShape &,
		     const vector<const Vells*>& values)
{
  // if dealing with a single child, reduce
  if( values.size() == 1 )
  {
    if( hasReductionAxes() )  // reduce along axes 
      return apply(VellsMath::max,*values[0],flagmask_[0]);
    else                      // reduce to single value
      return max(*(values[0]),flagmask_[0]);
  }
  else // else take max across all Vells, ignoring flagged values
  {
    // flagged values are replaced by this, so that they are never picked if there are any unflagged ones
    const double flagval = -std::numeric_limits<double>::max();
    bool has_res = false,have_flags = false;
    Vells res;
    for( uint i=0; i<values.size(); i++ )
      if( values[i] )
      {
        Vells val = *values[i];
        if( flagmask_[i] && val.hasDataFlags() )
        {
          val = replaceFlagged(val,flagval,flagmask_[i]);
          have_flags = true;
        }
        res = has_res ? max(res,val) : val;
        has_res = true;
      }
    // if everything is flagged, return 0
    if( have_flags )
      res.replaceFlaggedValues(res.whereEq(flagval),0.);
    return res;
  }
}

} // namespace Meq
