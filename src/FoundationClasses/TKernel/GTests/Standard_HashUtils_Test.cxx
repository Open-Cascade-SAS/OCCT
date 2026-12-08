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

#include <Standard_HashUtils.hxx>

#include <gtest/gtest.h>

#include <array>

TEST(Standard_HashUtilsTest, FNVUnsignedBytesUseCanonicalValues)
{
  const std::array<uint8_t, 4> aBytes = {0x00u, 0x7fu, 0x80u, 0xffu};
  EXPECT_EQ(opencascade::FNVHash::FNVHash1A(aBytes.data(),
                                            static_cast<int>(aBytes.size()),
                                            opencascade::FNVHash::optimalSeed<uint32_t>()),
            0x84657fcdu);
  EXPECT_EQ(opencascade::FNVHash::FNVHash64A(aBytes.data(),
                                             static_cast<int>(aBytes.size()),
                                             opencascade::FNVHash::optimalSeed<uint64_t>()),
            0x29bdf07e674617edull);
}

TEST(Standard_HashUtilsTest, FNVUnsignedBytesCanBeUpdatedIncrementally)
{
  const std::array<uint8_t, 4> aBytes = {0x00u, 0x7fu, 0x80u, 0xffu};
  const uint64_t               aComplete =
    opencascade::FNVHash::FNVHash64A(aBytes.data(),
                                     static_cast<int>(aBytes.size()),
                                     opencascade::FNVHash::optimalSeed<uint64_t>());
  const uint64_t aFirst =
    opencascade::FNVHash::FNVHash64A(aBytes.data(),
                                     2,
                                     opencascade::FNVHash::optimalSeed<uint64_t>());
  const uint64_t aIncremental = opencascade::FNVHash::FNVHash64A(aBytes.data() + 2, 2, aFirst);
  EXPECT_EQ(aIncremental, aComplete);
}

TEST(Standard_HashUtilsTest, MurmurFixedWidthReferenceVectors)
{
  const unsigned char aBytes[] = {129, 202, 19, 92, 165, 238, 55, 128, 201, 18, 91, 164, 237, 54,
                                  127, 200, 17, 90, 163, 236, 53, 126, 199, 16, 89, 162, 235, 52,
                                  125, 198, 15, 88, 161, 234, 51, 124, 197, 14, 87, 160};
  const uint32_t      anExpected32[] = {
    0xedd39288u, 0xadbaa7deu, 0x1d10b4b5u, 0x3cd4ebf4u, 0x2211efceu, 0x388db5a1u, 0x8de18110u,
    0x4237fa8au, 0x926983bcu, 0xc3c5c2b7u, 0xb0648ec0u, 0x393e044fu, 0x7fd7422au, 0x4832551au,
    0xd8c8d2c0u, 0x1d5e6d72u, 0x90afb114u, 0x42c6594cu, 0x0c68ef50u, 0xe0228f86u, 0x7984d791u,
    0x54dfdeddu, 0xeeaed165u, 0x4f047d19u, 0xd103a6ffu, 0x48cae629u, 0x869d5a6du, 0x07fd9daeu,
    0x435ddd61u, 0x5809e746u, 0x7f808512u, 0x46d481e2u, 0x472b0d2eu};
  const uint64_t anExpected64[] = {
    UINT64_C(0x1513eba9820e1cb4), UINT64_C(0x7ee67c374ee87b76), UINT64_C(0x23fff3fa1d00a218),
    UINT64_C(0xae7f718f65438181), UINT64_C(0x149f94a3bbd96f74), UINT64_C(0xb383739a78372ccb),
    UINT64_C(0xb5529b442ddeb692), UINT64_C(0x66375fe3ebb78d16), UINT64_C(0x55957c53a2d49846),
    UINT64_C(0x901c93cf4d6a8769), UINT64_C(0xb987288c3b058907), UINT64_C(0xfb7bbdd6112cf8ff),
    UINT64_C(0x1494e759c9ffc183), UINT64_C(0xf6eb2763a43908e3), UINT64_C(0x9ea41135de385133),
    UINT64_C(0x16559e654a288664), UINT64_C(0xd5b6ac99bb5fbe3a), UINT64_C(0xd1612f4a82dc81e1),
    UINT64_C(0x8c4d5f6ff3a294c8), UINT64_C(0x3867c865ca95aa5c), UINT64_C(0xf0f8e82d0582a32f),
    UINT64_C(0x1691ca0cfdb2e685), UINT64_C(0x3c1278f2cb461e74), UINT64_C(0xd4008f03403936d3),
    UINT64_C(0xe0900fdccae8fd54), UINT64_C(0x7d0282d4ed070b12), UINT64_C(0x1cbf8544bab91fbb),
    UINT64_C(0x75faa88d22ea8670), UINT64_C(0x2d67ba0823c24fb7), UINT64_C(0x3fce055760c0caee),
    UINT64_C(0x481610067323be59), UINT64_C(0x0c15481f863fb2c1), UINT64_C(0xca3b8e0397fd718d)};
  for (int aLength = 0; aLength <= 32; ++aLength)
  {
    SCOPED_TRACE(aLength);
    EXPECT_EQ((opencascade::hashBytes<unsigned char, uint32_t>(aBytes + 1, aLength)),
              anExpected32[aLength]);
    EXPECT_EQ((opencascade::hashBytes<unsigned char, uint64_t>(aBytes + 1, aLength)),
              anExpected64[aLength]);
  }
  EXPECT_EQ((opencascade::hashBytes<unsigned char, uint32_t>(nullptr, 0)), anExpected32[0]);
  EXPECT_EQ((opencascade::hashBytes<unsigned char, uint64_t>(nullptr, 0)), anExpected64[0]);
  EXPECT_EQ(opencascade::MurmurHash::MurmurHash2A(aBytes + 1, 23, 0), 0x1279785eu);
  EXPECT_EQ(opencascade::MurmurHash::MurmurHash64A(aBytes + 1, 23, 0),
            UINT64_C(0xf1816bc3311dcb33));
}

TEST(Standard_HashUtilsTest, MurmurBlocksUseLittleEndianOrder)
{
  const char aBytes[] = {0, 1, 2, 3, 4, 5, 6, 7};
  EXPECT_EQ(opencascade::MurmurHash::MurmurHashUtils::unaligned_load<uint32_t>(aBytes),
            0x03020100u);
  EXPECT_EQ(opencascade::MurmurHash::MurmurHashUtils::unaligned_load<uint64_t>(aBytes),
            UINT64_C(0x0706050403020100));
}
