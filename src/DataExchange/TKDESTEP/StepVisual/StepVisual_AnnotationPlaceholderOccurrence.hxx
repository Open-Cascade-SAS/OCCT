// Copyright (c) 2026 OPEN CASCADE SAS
//
// This file is part of Open CASCADE Technology software library.
//
// This library is free software; you can redistribute it and/or modify it under
// the terms of the GNU Lesser General Public License version 2.1 as published
// by the Free Software Foundation, with special exception defined in the file
// OCCT_LGPL_EXCEPTION.txt. Consult the file LICENSE_LGPL_21.txt included in OCCT
// distribution for complete text of the license and disclaimer of any warranty.
//
// Alternatively, this file may be used under the terms of Open CASCADE
// commercial license or contractual agreement.

#ifndef _StepVisual_AnnotationPlaceholderOccurrence_HeaderFile
#define _StepVisual_AnnotationPlaceholderOccurrence_HeaderFile

#include <NCollection_HArray1.hxx>
#include <StepVisual_AnnotationOccurrence.hxx>
#include <Standard_Type.hxx>

class StepShape_GeometricSet;
class StepVisual_PresentationStyleAssignment;
class TCollection_HAsciiString;

//! AP242 annotation whose geometric set locates text in a draughting callout.
class StepVisual_AnnotationPlaceholderOccurrence : public StepVisual_AnnotationOccurrence
{
public:
  //! Values of annotation_placeholder_occurrence_role.
  enum class RoleType
  {
    AnnotationText,
    GpsData
  };

  //! Creates an empty occurrence for the STEP reader.
  Standard_EXPORT StepVisual_AnnotationPlaceholderOccurrence();

  //! Initializes the occurrence and retains the styles and geometric set.
  //! @param[in] theName annotation name
  //! @param[in] theStyles presentation style assignments
  //! @param[in] theItem geometric set containing the text placement
  //! @param[in] theRole kind of annotation
  //! @param[in] theLineSpacing positive line spacing in representation length units
  Standard_EXPORT void Init(
    const occ::handle<TCollection_HAsciiString>& theName,
    const occ::handle<NCollection_HArray1<occ::handle<StepVisual_PresentationStyleAssignment>>>&
                                               theStyles,
    const occ::handle<StepShape_GeometricSet>& theItem,
    RoleType                                   theRole,
    double                                     theLineSpacing);

  //! @return The kind of annotation represented by the placeholder.
  RoleType Role() const { return myRole; }

  //! @return Line spacing in representation length units.
  double LineSpacing() const { return myLineSpacing; }

  DEFINE_STANDARD_RTTIEXT(StepVisual_AnnotationPlaceholderOccurrence,
                          StepVisual_AnnotationOccurrence)

private:
  RoleType myRole        = RoleType::AnnotationText; //!< Text or geometric product specification.
  double   myLineSpacing = 0.0; //!< Line spacing in representation length units.
};

#endif // _StepVisual_AnnotationPlaceholderOccurrence_HeaderFile
