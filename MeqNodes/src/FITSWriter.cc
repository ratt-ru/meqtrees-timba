//# FITSWriter.cc: Write a Result to a FITS file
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
//# $Id$

#include <MeqNodes/FITSWriter.h>
#include <MeqNodes/FITSUtils.h>
#include <MEQ/MeqVocabulary.h>
#include <MEQ/Request.h>
#include <MEQ/Result.h>
#include <MEQ/VellsSlicer.h>
#include <MEQ/AID-Meq.h>
#include <MeqNodes/AID-MeqNodes.h>
#include <unistd.h>

//#define DEBUG
namespace Meq {

const HIID FFilename= AidFilename;


//##ModelId=400E5355029C
FITSWriter::FITSWriter()
	: Node(1)
{

}

//##ModelId=400E5355029D
FITSWriter::~FITSWriter()
{}

void FITSWriter::setStateImpl (DMI::Record::Ref &rec,bool initializing)
{
	Node::setStateImpl(rec,initializing);

	rec[FFilename].get(filename_,initializing);
#ifdef DEBUG
  cout<<"File Name ="<<filename_<<endl;
#endif

}

 
int FITSWriter::getResult (Result::Ref &resref, 
                       const std::vector<Result::Ref> &childres,
                       const Request &request,bool)
{

  const Result &chres = *( childres.front() );

	//no vellsets
	if (chres.numVellSets()==0) {
    resref=childres[0];
    return 0;
	}
  const int nvs = chres.numVellSets();
  // Different vellsets can have different shapes (i.e. they can be constant along some axes), and may be a mix of real
  // and complex. All images in the file are written with the same type, and with the same shape, which has to cover all
  // the vellsets.
  Vells::Shape shape;
  bool is_complex = false;
  for( int ivs=0; ivs<nvs; ivs++ )
  {
    const Vells &invells = chres.vellSet(ivs).getValue();
    FailWhen(!Axis::mergeShape(shape,invells.shape()),"child result contains vellsets of incompatible shapes");
    is_complex |= invells.isComplex();
  }
#ifdef DEBUG
  cout<<"Shape ="<<shape<<endl;
#endif

  const int naxis = shape.size();
  std::vector<long int> naxes(shape.begin(),shape.end());
  // cell centers along each axis, if we have cells
  std::vector< std::vector<double> > centers(naxis);
  std::vector<double *> cells(naxis);
  if( chres.hasCells() )
  {
    const Cells &incells = chres.cells();
    for( int iaxis=0; iaxis<naxis; iaxis++ )
    {
      const blitz::Array<double,1> xx = incells.center(iaxis);
      if( naxes[iaxis] > xx.extent(0) )
        naxes[iaxis] = xx.extent(0); //sanity check
      for( int i=0; i<naxes[iaxis]; i++ )
        centers[iaxis].push_back(xx(i));
      cells[iaxis] = centers[iaxis].empty() ? 0 : &( centers[iaxis][0] );
    }
  }

  // collect the images. For complex data, these are pairs of real and imaginary images
  std::vector<Vells> images;
  for( int ivs=0; ivs<nvs; ivs++ )
  {
    // adding a null array expands the values to the full shape
    const Vells invells = chres.vellSet(ivs).getValue() + Vells(0.,shape,true);
    if( !is_complex )
      images.push_back(invells);
    else if( invells.isComplex() )
    {
      images.push_back(VellsMath::real(invells));
      images.push_back(VellsMath::imag(invells));
    }
    else
    {
      images.push_back(invells);
      images.push_back(Vells(0.,shape,true));
    }
  }
  std::vector<double *> data;
  for( uint i=0; i<images.size(); i++ )
    data.push_back(const_cast<double *>(images[i].realStorage()));

  unlink(filename_.c_str());
  int flag = write_fits_file(filename_.c_str(),&data[0],nvs,
                 chres.hasCells() && naxis ? &cells[0] : 0,naxis,&naxes[0],is_complex);

	//keep the original result
  resref=childres[0];
 return flag;
}


} // namespace Meq
