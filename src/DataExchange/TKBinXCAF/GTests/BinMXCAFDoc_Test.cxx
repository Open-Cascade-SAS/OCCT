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

#include <BinMXCAFDoc_DimTolDriver.hxx>
#include <BinMXCAFDoc_NoteBinDataDriver.hxx>
#include <BinMXCAFDoc_VisMaterialDriver.hxx>
#include <BinObjMgt_Persistent.hxx>
#include <BinObjMgt_RRelocationTable.hxx>
#include <Message.hxx>
#include <Message_Messenger.hxx>
#include <NCollection_Buffer.hxx>
#include <NCollection_IndexedMap.hxx>
#include <TCollection_HAsciiString.hxx>
#include <XCAFDoc_DimTol.hxx>
#include <XCAFDoc_NoteBinData.hxx>
#include <XCAFDoc_VisMaterial.hxx>

#include <gtest/gtest.h>

#include <cstring>

namespace
{
//! Size that the short records declare.
constexpr int THE_SIZE = 1000000;

//==================================================================================================

//! Reads theRecord from theStart into theAttribute with theDriver.
bool readRecord(const occ::handle<BinMDF_ADriver>& theDriver,
                BinObjMgt_Persistent&              theRecord,
                const int                          theStart,
                const occ::handle<TDF_Attribute>&  theAttribute)
{
  BinObjMgt_RRelocationTable aRelocTable;
  theRecord.SetPosition(theStart);
  return theDriver->Paste(theRecord, theAttribute, aRelocTable);
}

//==================================================================================================

//! Stores theSource into a record and reads the record back into theTarget.
bool roundTrip(const occ::handle<BinMDF_ADriver>& theDriver,
               const occ::handle<TDF_Attribute>&  theSource,
               const occ::handle<TDF_Attribute>&  theTarget)
{
  BinObjMgt_Persistent aRecord;
  aRecord.Init();
  const int                                               aStart = aRecord.Position();
  NCollection_IndexedMap<occ::handle<Standard_Transient>> aStored;
  theDriver->Paste(theSource, aRecord, aStored);
  return readRecord(theDriver, aRecord, aStart, theTarget);
}
} // namespace

//==================================================================================================

TEST(BinMXCAFDocTest, NoteBinDataDriver_SizeLargerThanRecord_Fails)
{
  BinObjMgt_Persistent aRecord;
  aRecord.Init();
  const int aStart = aRecord.Position();
  // User name, time stamp, title, MIME type and a size with no bytes behind it.
  aRecord << TCollection_ExtendedString("u") << TCollection_ExtendedString("t");
  aRecord << TCollection_ExtendedString("n") << TCollection_AsciiString("text/plain") << THE_SIZE;

  const occ::handle<XCAFDoc_NoteBinData> aNote = new XCAFDoc_NoteBinData();
  EXPECT_FALSE(readRecord(new BinMXCAFDoc_NoteBinDataDriver(Message::DefaultMessenger()),
                          aRecord,
                          aStart,
                          aNote));
  EXPECT_EQ(aNote->Size(), 0);
}

//==================================================================================================

TEST(BinMXCAFDocTest, VisMaterialDriver_TextureSizeLargerThanRecord_Fails)
{
  BinObjMgt_Persistent aRecord;
  aRecord.Init();
  const int aStart = aRecord.Position();
  // Version 1.1, face culling, alpha mode, alpha cut off.
  aRecord.PutByte(1).PutByte(1).PutByte(0).PutByte(0).PutShortReal(0.5f);
  // A PBR material: base color (4), emissive factor (3), metallic, roughness.
  aRecord.PutBoolean(true);
  for (int anIndex = 0; anIndex < 9; ++anIndex)
  {
    aRecord.PutShortReal(0.5f);
  }
  // Base color texture held in a buffer: name, flag and a size with no bytes behind it.
  aRecord.PutAsciiString("t").PutBoolean(true).PutInteger(THE_SIZE);

  const occ::handle<XCAFDoc_VisMaterial> aMaterial = new XCAFDoc_VisMaterial();
  EXPECT_FALSE(readRecord(new BinMXCAFDoc_VisMaterialDriver(Message::DefaultMessenger()),
                          aRecord,
                          aStart,
                          aMaterial));
}

//==================================================================================================

TEST(BinMXCAFDocTest, NoteBinDataDriver_StoredNote_ReadsBack)
{
  const occ::handle<NCollection_HArray1<uint8_t>> aBytes = new NCollection_HArray1<uint8_t>(1, 3);
  aBytes->Init(7);
  const occ::handle<XCAFDoc_NoteBinData> aNote = new XCAFDoc_NoteBinData();
  aNote->XCAFDoc_Note::Set("u", "t");
  aNote->Set("n", "text/plain", aBytes);

  const occ::handle<XCAFDoc_NoteBinData> aNoteRead = new XCAFDoc_NoteBinData();
  EXPECT_TRUE(
    roundTrip(new BinMXCAFDoc_NoteBinDataDriver(Message::DefaultMessenger()), aNote, aNoteRead));
  EXPECT_EQ(aNoteRead->Size(), 3);
}

//==================================================================================================

TEST(BinMXCAFDocTest, DimTolDriver_StoredValues_ReadBack)
{
  const occ::handle<NCollection_HArray1<double>> aValues = new NCollection_HArray1<double>(1, 3);
  aValues->Init(7.5);
  const occ::handle<XCAFDoc_DimTol> aDimTol = new XCAFDoc_DimTol();
  aDimTol->Set(1, aValues, new TCollection_HAsciiString("n"), new TCollection_HAsciiString("d"));

  const occ::handle<XCAFDoc_DimTol> aDimTolRead = new XCAFDoc_DimTol();
  EXPECT_TRUE(
    roundTrip(new BinMXCAFDoc_DimTolDriver(Message::DefaultMessenger()), aDimTol, aDimTolRead));
  ASSERT_FALSE(aDimTolRead->GetVal().IsNull());
  EXPECT_EQ(aDimTolRead->GetVal()->Length(), 3);
}

//==================================================================================================

TEST(BinMXCAFDocTest, VisMaterialDriver_StoredTextureBuffer_ReadsBack)
{
  const occ::handle<NCollection_Buffer> aBuffer =
    new NCollection_Buffer(NCollection_BaseAllocator::CommonBaseAllocator(), 16);
  std::memset(aBuffer->ChangeData(), 7, 16);
  XCAFDoc_VisMaterialPBR aPbr;
  aPbr.IsDefined        = true;
  aPbr.BaseColorTexture = new Image_Texture(aBuffer, "t");

  const occ::handle<XCAFDoc_VisMaterial> aMaterial = new XCAFDoc_VisMaterial();
  aMaterial->SetPbrMaterial(aPbr);

  const occ::handle<XCAFDoc_VisMaterial> aMaterialRead = new XCAFDoc_VisMaterial();
  EXPECT_TRUE(roundTrip(new BinMXCAFDoc_VisMaterialDriver(Message::DefaultMessenger()),
                        aMaterial,
                        aMaterialRead));
  const occ::handle<Image_Texture>& aTexture = aMaterialRead->PbrMaterial().BaseColorTexture;
  ASSERT_FALSE(aTexture.IsNull());
  EXPECT_EQ(aTexture->DataBuffer()->Size(), 16U);
}
