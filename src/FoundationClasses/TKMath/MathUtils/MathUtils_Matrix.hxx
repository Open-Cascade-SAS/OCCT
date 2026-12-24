// Created on: 1991-05-07
// Created by: Laurent PAINNOT
// Copyright (c) 1991-1999 Matra Datavision
// Copyright (c) 1999-2014 OPEN CASCADE SAS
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

#ifndef _MathUtils_Matrix_HeaderFile
#define _MathUtils_Matrix_HeaderFile

#include <Standard.hxx>
#include <Standard_DefineAlloc.hxx>

#include <NCollection_Array2.hxx>
#include <Standard_OStream.hxx>

#include <array>

// resolve name collisions with X11 headers
#ifdef Opposite
  #undef Opposite
#endif

template <typename T = double>
class MathUtils_VectorBase;
using MathUtils_Vector = MathUtils_VectorBase<double>;

//! Matrix of double values with arbitrary index bounds, stored by rows in one block.
//! Up to 64 values are stored inside object, more on heap.
//! Assignment copies values and keeps bounds; dimensions must be equal.
//! In builds with checks, an index outside bounds raises Standard_OutOfRange, and operands of
//! incompatible dimensions raise Standard_DimensionError.
//! Compound assignment, Add(), Subtract() and Multiply() need no temporary matrices.
//! @code
//!   MathUtils_Matrix aMat(1, 2, 1, 3, 0.0); // rows 1..2, columns 1..3
//!   aMat(1, 3) = 2.0;
//! @endcode
class MathUtils_Matrix
{
  static constexpr size_t THE_BUFFER_SIZE = 64;

public:
  DEFINE_STANDARD_ALLOC

  //! Constructs a non-initialized zero-based matrix.
  inline explicit MathUtils_Matrix(size_t theNbRows, size_t theNbColumns);

  //! Constructs a zero-based matrix initialized to theInitialValue.
  inline explicit MathUtils_Matrix(size_t theNbRows, size_t theNbColumns, double theInitialValue);

  //! Non-initialized matrix with given bounds; bad bounds raise in builds with checks.
  inline MathUtils_Matrix(const int theLowerRow,
                          const int theUpperRow,
                          const int theLowerCol,
                          const int theUpperCol);

  //! Constructs a matrix with given bounds and all values equal to theInitialValue.
  inline MathUtils_Matrix(const int    theLowerRow,
                          const int    theUpperRow,
                          const int    theLowerCol,
                          const int    theUpperCol,
                          const double theInitialValue);

  //! Takes ownership of theArray. If it is a view, its values must outlive matrix.
  //! @code
  //!   double aValues[2][3];
  //!   MathUtils_Matrix aView(NCollection_Array2<double>(aValues[0][0], 1, 2, 1, 3));
  //! @endcode
  inline explicit MathUtils_Matrix(NCollection_Array2<double>&& theArray) noexcept;

  //! Copies values and bounds.
  inline MathUtils_Matrix(const MathUtils_Matrix& theOther);

  //! Move constructor. Borrowed data larger than buffer is copied, which allocates.
  inline MathUtils_Matrix(MathUtils_Matrix&& theOther) noexcept;

  //! Sets all elements to theInitialValue.
  void Init(const double theInitialValue) noexcept { myArray.Init(theInitialValue); }

  //! Returns number of rows.
  int RowNumber() const noexcept { return myArray.NbRows(); }

  //! Returns the number of rows as an unsigned size.
  size_t RowSize() const noexcept { return myArray.RowSize(); }

  //! Returns number of columns.
  int ColNumber() const noexcept { return myArray.NbColumns(); }

  //! Returns the number of columns as an unsigned size.
  size_t ColSize() const noexcept { return myArray.ColSize(); }

  //! Returns index of first row.
  int LowerRow() const noexcept { return myArray.LowerRow(); }

  //! Returns index of last row.
  int UpperRow() const noexcept { return myArray.UpperRow(); }

  //! Returns index of first column.
  int LowerCol() const noexcept { return myArray.LowerCol(); }

  //! Returns index of last column.
  int UpperCol() const noexcept { return myArray.UpperCol(); }

  //! Determinant of a square matrix; 0 if singular or if an element is not finite.
  Standard_EXPORT double Determinant() const;

  //! Transposes this square matrix.
  inline void Transpose();

  //! Inverts in place by LU; throws StdFail_NotDone for a singular or non-finite matrix.
  Standard_EXPORT void Invert();

  //! Multiplies all elements by theRight.
  inline void operator*=(const double theRight) noexcept;

  //! Returns matrix with all elements multiplied by theRight.
  [[nodiscard]] inline MathUtils_Matrix operator*(const double theRight) const;

  friend MathUtils_Matrix operator*(const double theLeft, const MathUtils_Matrix& theRight)
  {
    return theRight * theLeft;
  }

  //! Divides all elements; builds with checks raise Standard_DivideByZero near zero.
  inline void operator/=(const double theRight);

  //! Returns matrix with all elements divided by theRight, see operator/=().
  [[nodiscard]] inline MathUtils_Matrix operator/(const double theRight) const;

  //! Adds theRight of same dimensions.
  inline void operator+=(const MathUtils_Matrix& theRight);

  //! Returns sum of two matrices of same dimensions.
  [[nodiscard]] inline MathUtils_Matrix operator+(const MathUtils_Matrix& theRight) const;

  //! Sets this matrix to theLeft + theRight, all of same dimensions.
  inline void Add(const MathUtils_Matrix& theLeft, const MathUtils_Matrix& theRight);

  //! Subtracts theRight of same dimensions.
  inline void operator-=(const MathUtils_Matrix& theRight);

  //! Returns difference of two matrices of same dimensions.
  [[nodiscard]] inline MathUtils_Matrix operator-(const MathUtils_Matrix& theRight) const;

  //! Copies theMatrix into given block, whose size must match.
  inline void Set(const int               theI1,
                  const int               theI2,
                  const int               theJ1,
                  const int               theJ2,
                  const MathUtils_Matrix& theMatrix);

  //! Copies theVector of ColNumber() elements into row theRow.
  Standard_EXPORT void SetRow(const int theRow, const MathUtils_Vector& theVector);

  //! Copies theVector of RowNumber() elements into column theCol.
  Standard_EXPORT void SetCol(const int theCol, const MathUtils_Vector& theVector);

  //! Sets diagonal elements of this square matrix to theValue.
  inline void SetDiag(const double theValue);

  //! Returns a copy of row theRow.
  Standard_EXPORT MathUtils_Vector Row(const int theRow) const;

  //! Returns a copy of column theCol.
  Standard_EXPORT MathUtils_Vector Col(const int theCol) const;

  //! Swaps two rows.
  Standard_EXPORT void SwapRow(const int theRow1, const int theRow2);

  //! Swaps two columns.
  Standard_EXPORT void SwapCol(const int theCol1, const int theCol2);

  //! Returns transposed matrix.
  [[nodiscard]] inline MathUtils_Matrix Transposed() const;

  //! Returns inverse of this square matrix, see Invert().
  Standard_EXPORT MathUtils_Matrix Inverse() const;

  //! Returns product of transposed matrix with theRight of as many rows.
  inline MathUtils_Matrix TMultiply(const MathUtils_Matrix& theRight) const;

  //! Sets this matrix to product of column theLeft with row theRight.
  Standard_EXPORT void Multiply(const MathUtils_Vector& theLeft, const MathUtils_Vector& theRight);

  //! Sets this matrix to theLeft * theRight.
  inline void Multiply(const MathUtils_Matrix& theLeft, const MathUtils_Matrix& theRight);

  //! Sets this matrix to product of transposed theTLeft with theRight.
  inline void TMultiply(const MathUtils_Matrix& theTLeft, const MathUtils_Matrix& theRight);

  //! Sets this matrix to theLeft - theRight, all of same dimensions.
  inline void Subtract(const MathUtils_Matrix& theLeft, const MathUtils_Matrix& theRight);

  //! Returns element (theRow, theCol).
  const double& Value(const int theRow, const int theCol) const
  {
    return myArray.Value(theRow, theCol);
  }

  //! Returns element (theRow, theCol) for reading and writing.
  double& Value(const int theRow, const int theCol) { return myArray.ChangeValue(theRow, theCol); }

  const double& operator()(const int theRow, const int theCol) const
  {
    return Value(theRow, theCol);
  }

  double& operator()(const int theRow, const int theCol) { return Value(theRow, theCol); }

  //! Accesses an element by zero-based row and column offsets.
  const double& At(size_t theRow, size_t theCol) const { return myArray.At(theRow, theCol); }

  //! Accesses an element by zero-based row and column offsets in read-write mode.
  double& ChangeAt(size_t theRow, size_t theCol) { return myArray.ChangeAt(theRow, theCol); }

  //! Returns values as an array with bounds of this matrix.
  const NCollection_Array2<double>& Array2() const noexcept { return myArray; }

  //! Returns values for writing. Do not resize array or move it away.
  NCollection_Array2<double>& ChangeArray2() noexcept { return myArray; }

  //! Copies values of theOther and keeps bounds; dimensions must be equal.
  inline MathUtils_Matrix& operator=(const MathUtils_Matrix& theOther);

  //! Move assignment; an empty matrix takes dimensions of theOther.
  inline MathUtils_Matrix& operator=(MathUtils_Matrix&& theOther);

  //! Multiplies in place by a square matrix.
  inline void operator*=(const MathUtils_Matrix& theRight);

  //! Returns product of two matrices.
  [[nodiscard]] inline MathUtils_Matrix operator*(const MathUtils_Matrix& theRight) const;

  //! Returns product of this matrix with a vector.
  [[nodiscard]] Standard_EXPORT MathUtils_Vector operator*(const MathUtils_Vector& theRight) const;

  //! Returns matrix with opposite sign of all elements.
  [[nodiscard]] inline MathUtils_Matrix operator-() const;

  //! Prints dimensions and elements.
  friend inline Standard_OStream& operator<<(Standard_OStream&       theStream,
                                             const MathUtils_Matrix& theMatrix);

private:
  //! Returns number of rows or columns with given bounds.
  static inline size_t sizeOfBounds(const int theLower, const int theUpper);

  //! Returns an array of undefined values, stored in myBuffer if they fit.
  inline NCollection_Array2<double> makeArray(const int    theLowerRow,
                                              const size_t theNbRows,
                                              const int    theLowerCol,
                                              const size_t theNbColumns);

private:
  std::array<double, THE_BUFFER_SIZE> myBuffer; //!< storage of small matrices
  NCollection_Array2<double>          myArray;  //!< values, a view of myBuffer if small
};

#include <MathUtils_Matrix.lxx>

#endif // _MathUtils_Matrix_HeaderFile
