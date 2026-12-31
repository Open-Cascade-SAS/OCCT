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

#include <IGESCAFControl.hxx>
#include <Quantity_Color.hxx>

#include <gtest/gtest.h>

TEST(IGESCAFControlTest, EncodeColor_CubeCorners_ReturnsIgesCode)
{
  EXPECT_EQ(IGESCAFControl::EncodeColor(Quantity_Color(0., 0., 0., Quantity_TOC_RGB)), 1);
  EXPECT_EQ(IGESCAFControl::EncodeColor(Quantity_Color(1., 0., 0., Quantity_TOC_RGB)), 2);
  EXPECT_EQ(IGESCAFControl::EncodeColor(Quantity_Color(0., 1., 0., Quantity_TOC_RGB)), 3);
  EXPECT_EQ(IGESCAFControl::EncodeColor(Quantity_Color(0., 0., 1., Quantity_TOC_RGB)), 4);
  EXPECT_EQ(IGESCAFControl::EncodeColor(Quantity_Color(1., 1., 0., Quantity_TOC_RGB)), 5);
  EXPECT_EQ(IGESCAFControl::EncodeColor(Quantity_Color(1., 0., 1., Quantity_TOC_RGB)), 6);
  EXPECT_EQ(IGESCAFControl::EncodeColor(Quantity_Color(0., 1., 1., Quantity_TOC_RGB)), 7);
  EXPECT_EQ(IGESCAFControl::EncodeColor(Quantity_Color(1., 1., 1., Quantity_TOC_RGB)), 8);
}

TEST(IGESCAFControlTest, EncodeColor_NearCorner_ReturnsIgesCode)
{
  const Quantity_Color aNearRed(1. - 1.e-5, 1.e-5, 0., Quantity_TOC_RGB);
  EXPECT_EQ(IGESCAFControl::EncodeColor(aNearRed), 2);
}

TEST(IGESCAFControlTest, EncodeColor_NotCorner_ReturnsZero)
{
  EXPECT_EQ(IGESCAFControl::EncodeColor(Quantity_Color(0.5, 0., 0., Quantity_TOC_RGB)), 0);
  EXPECT_EQ(IGESCAFControl::EncodeColor(Quantity_Color(1., 1., 0.8, Quantity_TOC_RGB)), 0);
}
