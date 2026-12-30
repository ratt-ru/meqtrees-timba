//# Mean.cc: Take mean of a node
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

#include <MeqNodes/Mean.h>

#include <MEQ/Vells.h>

using namespace Meq::VellsMath;

namespace Meq {    

Mean::Mean ()
{
  allowMissingData();
}


//##ModelId=400E53550246
Vells Mean::evaluate (const Request&,const LoShape &shape,
		     const vector<const Vells*>& values)
{
  // if dealing with a single child, reduce
  if( values.size() == 1 )
  {
    if( hasReductionAxes() )  // reduce along axes 
      return apply(VellsMath::mean,*values[0],flagmask_[0]);
    else                      // reduce to single value
      return mean(*(values[0]),flagmask_[0]);
  }
  else // else take mean across all Vells, ignoring flagged values
  {
    Vells res;
    // number of unflagged values. This stays a scalar if there are no flags
    Vells ntot(0.);
    bool have_flags = false;
    for( uint i=0; i<values.size(); i++ )
      if( values[i] )
      {
        const Vells &val = *values[i];
        if( flagmask_[i] && val.hasDataFlags() )
        {
          res += replaceFlagged(val,0,flagmask_[i]);
          Vells unity(1.);
          unity.setDataFlags(val.dataFlags());
          ntot += replaceFlagged(unity,0,flagmask_[i]);
          have_flags = true;
        }
        else
        {
          res += val;
          ntot += 1.;
        }
      }
    // if everything is flagged, return 0
    if( have_flags )
      ntot.replaceFlaggedValues(ntot.whereEq(0.),1.);
    if( ntot.isScalar() && ntot.as<double>() == 0 )
      return res;
    return res/ntot;
  }
}

} // namespace Meq
