// Copyright (c) 1997-1999 Matra Datavision
// Copyright (c) 1999-2023 OPEN CASCADE SAS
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

#ifndef _MathUtils_VectorBase_HeaderFile
#define _MathUtils_VectorBase_HeaderFile

#include <NCollection_LocalArray.hxx>
#include <NCollection_Array1.hxx>
#include <gp_XY.hxx>
#include <gp_XYZ.hxx>

// resolve name collisions with X11 headers
#ifdef Opposite
  #undef Opposite
#endif

#include <MathUtils_Matrix.hxx>

#include <new>
#include <type_traits>
#include <utility>

//! Vector of arithmetic values with arbitrary index bounds, which Resize() can change.
//! Up to 32 values are stored inside object, more on heap.
//! Assignment copies values and keeps bounds; lengths must be equal.
//! In builds with checks, an index outside bounds raises Standard_OutOfRange, and operands of
//! different lengths raise Standard_DimensionError.
//! @code
//!   MathUtils_Vector aVector(-3, 5); // indices -3..5
//!   aVector(5) = 2.0;
//! @endcode
template <typename TheItemType>
class MathUtils_VectorBase
{
  static constexpr size_t THE_BUFFER_SIZE = 32;

  static_assert(std::is_arithmetic<TheItemType>::value,
                "MathUtils_VectorBase requires an arithmetic item type");

public:
  //! Constructs a non-initialized zero-based vector of theSize elements.
  inline explicit MathUtils_VectorBase(size_t theSize);

  //! Constructs a zero-based vector of theSize elements initialized to theInitialValue.
  inline explicit MathUtils_VectorBase(size_t theSize, TheItemType theInitialValue);

  //! Memory allocation
  DEFINE_STANDARD_ALLOC;
  DEFINE_NCOLLECTION_ALLOC;

public:
  //! Constructs a non-initialized vector; arguments are bounds, not size and value.
  inline MathUtils_VectorBase(const int theLower, const int theUpper);

  //! Vector with bounds theLower..theUpper, filled with theInitialValue.
  inline MathUtils_VectorBase(const int         theLower,
                              const int         theUpper,
                              const TheItemType theInitialValue);

  //! Takes ownership of theArray. If it is a view, its values must outlive vector.
  //! @code
  //!   MathUtils_Vector aView(NCollection_Array1<double>(aValues[0], 1, 3));
  //! @endcode
  inline explicit MathUtils_VectorBase(NCollection_Array1<TheItemType>&& theArray) noexcept;

  //! Constructor for converting gp_XY to MathUtils_VectorBase
  inline MathUtils_VectorBase(const gp_XY& theOther);

  //! Constructor for converting gp_XYZ to MathUtils_VectorBase
  inline MathUtils_VectorBase(const gp_XYZ& theOther);

  //! Initialize all the elements of a vector with "theInitialValue".
  void Init(const TheItemType theInitialValue);

  //! Constructs a copy for initialization.
  inline MathUtils_VectorBase(const MathUtils_VectorBase& theOther);

  //! Takes over an owned array; a borrowed one is copied, which may allocate.
  inline MathUtils_VectorBase(MathUtils_VectorBase&& theOther) noexcept;

  //! Returns the length of a vector
  int Length() const { return myArray.Length(); }

  //! Returns the number of elements.
  inline size_t Size() const noexcept { return myArray.Size(); }

  //! Returns the lower index of the vector
  inline int Lower() const { return myArray.Lower(); }

  //! Returns the upper index of the vector
  inline int Upper() const { return myArray.Upper(); }

  //! Returns Euclidean norm of this vector.
  inline double Norm() const;

  //! Returns the value of the square of the norm of a vector.
  inline double Norm2() const;

  //! Returns index of first largest element; NaN is ignored. Vector must not be empty.
  inline int Max() const;

  //! Returns index of first smallest element; NaN is ignored. Vector must not be empty.
  inline int Min() const;

  //! Divides by norm; builds with checks raise Standard_NullValue for a tiny norm.
  inline void Normalize();

  //! Returns vector divided by its norm, see Normalize().
  [[nodiscard]] inline MathUtils_VectorBase Normalized() const;

  //! Reverses order of elements.
  inline void Invert();

  //! Returns vector with reverse order of elements.
  inline MathUtils_VectorBase Inverse() const;

  //! Copies theV into elements theI1 to theI2 of this vector.
  //! Raises an exception if range is outside of vector or theV has another length.
  inline void Set(const int theI1, const int theI2, const MathUtils_VectorBase& theV);

  //! Elements between two indices in either order; keeps their indices.
  inline MathUtils_VectorBase Slice(const int theI1, const int theI2) const;

  //! Updates current vector by multiplying each element on current value.
  inline void operator*=(const TheItemType theRight);

  //! returns the product of a vector and a real value.
  [[nodiscard]] inline MathUtils_VectorBase operator*(const TheItemType theRight) const;

  friend inline MathUtils_VectorBase operator*(const TheItemType           theLeft,
                                               const MathUtils_VectorBase& theRight)
  {
    return theRight * theLeft;
  }

  //! Divides all elements; builds with checks raise Standard_DivideByZero near zero.
  inline void operator/=(const TheItemType theRight);

  //! Returns vector divided by theRight, see operator/=().
  [[nodiscard]] inline MathUtils_VectorBase operator/(const TheItemType theRight) const;

  //! Adds theRight of same length.
  inline void operator+=(const MathUtils_VectorBase& theRight);

  //! Returns sum of two vectors of same length. Add() needs no temporary.
  [[nodiscard]] inline MathUtils_VectorBase operator+(const MathUtils_VectorBase& theRight) const;

  //! Sets this vector to theLeft * theRight.
  inline void Multiply(const MathUtils_VectorBase& theLeft, const MathUtils_Matrix& theRight);

  //! Sets this vector to theLeft * theRight.
  inline void Multiply(const MathUtils_Matrix& theLeft, const MathUtils_VectorBase& theRight);

  //! Sets this vector to transposed(theTLeft) * theRight.
  inline void TMultiply(const MathUtils_Matrix& theTLeft, const MathUtils_VectorBase& theRight);

  //! Sets this vector to theLeft * transposed(theTRight).
  inline void TMultiply(const MathUtils_VectorBase& theLeft, const MathUtils_Matrix& theTRight);

  //! Sets this vector to theLeft + theRight, all of same length.
  inline void Add(const MathUtils_VectorBase& theLeft, const MathUtils_VectorBase& theRight);

  //! Sets this vector to theLeft - theRight, all of same length.
  inline void Subtract(const MathUtils_VectorBase& theLeft, const MathUtils_VectorBase& theRight);

  //! accesses the value of index "theNum" of a vector.
  const TheItemType& Value(const int theNum) const { return myArray(theNum); }

  //! accesses (in read or write mode) the value of index "theNum" of a vector.
  inline TheItemType& Value(const int theNum) { return myArray(theNum); }

  const TheItemType& operator()(const int theNum) const { return Value(theNum); }

  TheItemType& operator()(const int theNum) { return Value(theNum); }

  //! Accesses an element by zero-based offset.
  const TheItemType& At(size_t theIndex) const { return myArray.At(theIndex); }

  //! Accesses an element by zero-based offset in read-write mode.
  TheItemType& ChangeAt(size_t theIndex) { return myArray.ChangeAt(theIndex); }

  const TheItemType& operator[](size_t theIndex) const { return At(theIndex); }

  TheItemType& operator[](size_t theIndex) { return ChangeAt(theIndex); }

  //! Copies values and keeps bounds; lengths must be equal.
  inline MathUtils_VectorBase& operator=(const MathUtils_VectorBase& theOther);

  //! Move assignment; an empty vector takes length of theOther.
  inline MathUtils_VectorBase& operator=(MathUtils_VectorBase&& theOther);

  //! Returns inner product; raises an exception if lengths are not equal.
  [[nodiscard]] inline TheItemType operator*(const MathUtils_VectorBase& theRight) const;

  //! returns the product of a vector by a matrix.
  [[nodiscard]] inline MathUtils_VectorBase operator*(const MathUtils_Matrix& theRight) const;

  //! returns the opposite of a vector.
  [[nodiscard]] inline MathUtils_VectorBase operator-() const;

  //! Subtracts theRight of same length.
  inline void operator-=(const MathUtils_VectorBase& theRight);

  //! Returns difference of two vectors of same length. Subtract() needs no temporary.
  [[nodiscard]] inline MathUtils_VectorBase operator-(const MathUtils_VectorBase& theRight) const;

  //! Sets this vector to theLeft * theRight.
  inline void Multiply(const TheItemType theLeft, const MathUtils_VectorBase& theRight);

  //! Returns values as an array with bounds of this vector.
  const NCollection_Array1<TheItemType>& Array1() const noexcept { return myArray; }

  //! Returns values for writing. Do not resize array or move it away.
  NCollection_Array1<TheItemType>& ChangeArray1() noexcept { return myArray; }

  //! Resizes the vector to a new size, keeping the same lower bound.
  //! The first min(old size, new size) elements are preserved; new elements are uninitialized.
  //! @param[in] theSize new size of the vector
  inline void Resize(const size_t theSize);

  //! Resizes vector and changes its bounds; another size detaches borrowed storage.
  //! Copied elements keep their offset from first element; others are uninitialized.
  //! @pre The number of elements is non-negative and fits in int.
  //! @param[in] theLower new lower index
  //! @param[in] theUpper new upper index; theLower - 1 defines an empty vector
  //! @param[in] theToCopyData whether to preserve existing values when the size changes
  inline void Resize(const int theLower, const int theUpper, const bool theToCopyData = true);

  //! Prints length and elements.
  friend inline Standard_OStream& operator<<(Standard_OStream&           theO,
                                             const MathUtils_VectorBase& theVec)
  {
    theO << "MathUtils_Vector of Length = " << theVec.Length() << "\n";
    for (int anIndex = theVec.Lower(); anIndex <= theVec.Upper(); ++anIndex)
    {
      theO << "MathUtils_Vector(" << anIndex << ") = " << theVec(anIndex) << "\n";
    }
    return theO;
  }

private:
  //! Returns number of elements with indices theLower..theUpper.
  static inline size_t sizeOfBounds(const int theLower, const int theUpper);

  //! Returns offset of first element which is not NaN, or last offset if there is none.
  inline size_t firstNumber() const;

private:
  TheItemType                     myBuffer[THE_BUFFER_SIZE]; //!< storage of short vectors
  NCollection_Array1<TheItemType> myArray; //!< values, a view of myBuffer if short
};

#include <MathUtils_VectorBase.lxx>

#endif
