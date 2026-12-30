// Copyright (c) 2025 OPEN CASCADE SAS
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

#include <OSD_Path.hxx>
#include <OSD_File.hxx>
#include <OSD_Process.hxx>
#include <TCollection_AsciiString.hxx>

#include <gtest/gtest.h>

// Test fixture for OSD_Path tests
class OSD_PathTest : public testing::Test
{
protected:
  void SetUp() override {}

  void TearDown() override {}
};

TEST_F(OSD_PathTest, DosAbsolutePaths)
{
  // Test DOS absolute paths
  EXPECT_TRUE(OSD_Path::IsAbsolutePath("c:\\folder\\file.png"));
  EXPECT_TRUE(OSD_Path::IsDosPath("c:\\folder\\file.png"));
  EXPECT_FALSE(OSD_Path::IsRelativePath("c:\\folder\\file.png"));
  EXPECT_FALSE(OSD_Path::IsUnixPath("c:\\folder\\file.png"));
  EXPECT_FALSE(OSD_Path::IsUncPath("c:\\folder\\file.png"));

  // Test DOS root
  EXPECT_TRUE(OSD_Path::IsAbsolutePath("D:\\"));
  EXPECT_TRUE(OSD_Path::IsDosPath("D:\\"));

  // Test single file on DOS drive
  EXPECT_TRUE(OSD_Path::IsAbsolutePath("c:\\file.png"));
  EXPECT_TRUE(OSD_Path::IsDosPath("c:\\file.png"));
}

#ifdef _WIN32

//==================================================================================================

TEST_F(OSD_PathTest, DosDriveRelativePathRoundTrip)
{
  OSD_Path aPath("C:folder\\file.txt", OSD_WindowsNT);

  EXPECT_STREQ("C:", aPath.Disk().ToCString());
  EXPECT_STREQ("folder|", aPath.Trek().ToCString());
  TCollection_AsciiString aSystemName;
  aPath.SystemName(aSystemName, OSD_WindowsNT);
  EXPECT_STREQ("C:folder/file.txt", aSystemName.ToCString());
}

//==================================================================================================

TEST_F(OSD_PathTest, DosDriveRelativePath_NoFolder_StaysRelative)
{
  const OSD_Path aPath("C:file.txt", OSD_WindowsNT);

  EXPECT_STREQ("C:", aPath.Disk().ToCString());
  EXPECT_TRUE(aPath.Trek().IsEmpty());
  TCollection_AsciiString aSystemName;
  aPath.SystemName(aSystemName, OSD_WindowsNT);
  EXPECT_STREQ("C:file.txt", aSystemName.ToCString());
}

//==================================================================================================

TEST_F(OSD_PathTest, DosRootPath_RoundTrip)
{
  const OSD_Path aPath("C:\\file.txt", OSD_WindowsNT);

  EXPECT_STREQ("|", aPath.Trek().ToCString());
  TCollection_AsciiString aSystemName;
  aPath.SystemName(aSystemName, OSD_WindowsNT);
  EXPECT_STREQ("C:/file.txt", aSystemName.ToCString());
}

//==================================================================================================

TEST_F(OSD_PathTest, UncPath_RoundTrip)
{
  for (const char* aName : {"//Server", "//Server/file.txt", "//Server/Share/folder/file.txt"})
  {
    TCollection_AsciiString aSystemName;
    OSD_Path(aName, OSD_WindowsNT).SystemName(aSystemName, OSD_WindowsNT);
    EXPECT_STREQ(aName, aSystemName.ToCString());
  }
}

//==================================================================================================

TEST_F(OSD_PathTest, UncPath_UpTrek_KeepsRoot)
{
  OSD_Path aPath("\\\\Server\\Share\\file.txt", OSD_WindowsNT);
  aPath.UpTrek();
  EXPECT_STREQ("||Server|", aPath.Trek().ToCString());
  aPath.UpTrek();
  EXPECT_STREQ("||", aPath.Trek().ToCString());
  aPath.UpTrek();
  EXPECT_STREQ("||", aPath.Trek().ToCString());
}

//==================================================================================================

TEST_F(OSD_PathTest, EmptyTrek_InsertAndValue)
{
  OSD_Path aPath("file.txt", OSD_WindowsNT);
  EXPECT_TRUE(aPath.TrekValue(1).IsEmpty());
  aPath.InsertATrek("", 1);
  EXPECT_TRUE(aPath.Trek().IsEmpty());
  aPath.InsertATrek("folder", 1);
  EXPECT_STREQ("folder|", aPath.Trek().ToCString());
}

//==================================================================================================

TEST_F(OSD_PathTest, DosPathLongerThanMaxPath_RoundTrip)
{
  TCollection_AsciiString aFullName("C:/");
  for (int i = 0; i < 40; ++i)
  {
    aFullName += "long_folder/";
  }
  aFullName += "file.txt";

  TCollection_AsciiString aSystemName;
  OSD_Path(aFullName, OSD_WindowsNT).SystemName(aSystemName, OSD_WindowsNT);
  EXPECT_STREQ(aFullName.ToCString(), aSystemName.ToCString());
}
#endif

TEST_F(OSD_PathTest, UncPaths)
{
  // Test UNC paths
  EXPECT_TRUE(OSD_Path::IsAbsolutePath("\\\\share\\file.pdf"));
  EXPECT_TRUE(OSD_Path::IsUncPath("\\\\share\\file.pdf"));
  EXPECT_FALSE(OSD_Path::IsDosPath("\\\\share\\file.pdf"));
  EXPECT_FALSE(OSD_Path::IsUnixPath("\\\\share\\file.pdf"));
}

// fclasses/bugs/bug23852: UNC paths must retain their server/share trek and
// split the file name and extension consistently on every host.
TEST_F(OSD_PathTest, FClassesBug_23852_UncPathComponents)
{
#if defined(_WIN32) || defined(__WIN32__)
  OSD_Path aPath("\\\\Server\\Shared\\Folder\\File.Extension");
#else
  OSD_Path aPath("//Server/Shared/Folder/File.Extension");
#endif

  EXPECT_STREQ("||Server|Shared|Folder|", aPath.Trek().ToCString());
  EXPECT_STREQ("File", aPath.Name().ToCString());
  EXPECT_STREQ(".Extension", aPath.Extension().ToCString());

#if defined(_WIN32) || defined(__WIN32__)
  // DRAW also covers the slash-separated spelling on Windows.
  OSD_Path aSlashPath("//Server/Shared/Folder/File.Extension");
  EXPECT_STREQ("||Server|Shared|Folder|", aSlashPath.Trek().ToCString());
  EXPECT_STREQ("File", aSlashPath.Name().ToCString());
  EXPECT_STREQ(".Extension", aSlashPath.Extension().ToCString());
#endif
}

TEST_F(OSD_PathTest, NtExtendedPaths)
{
  // Test NT Extended paths
  EXPECT_TRUE(OSD_Path::IsAbsolutePath("\\\\?\\C:\\documents\\file.docx"));
  EXPECT_TRUE(OSD_Path::IsNtExtendedPath("\\\\?\\C:\\documents\\file.docx"));
  EXPECT_FALSE(OSD_Path::IsUncPath("\\\\?\\C:\\documents\\file.docx"));
}

TEST_F(OSD_PathTest, UncExtendedPaths)
{
  // Test UNC Extended paths
  EXPECT_TRUE(OSD_Path::IsAbsolutePath("\\\\?\\UNC\\server\\share\\file.zip"));
  EXPECT_TRUE(OSD_Path::IsUncPath("\\\\?\\UNC\\server\\share\\file.zip"));
  EXPECT_TRUE(OSD_Path::IsNtExtendedPath("\\\\?\\UNC\\server\\share\\file.zip"));
  EXPECT_TRUE(OSD_Path::IsUncExtendedPath("\\\\?\\UNC\\server\\share\\file.zip"));
}

TEST_F(OSD_PathTest, RemoteProtocolPaths)
{
  // Test remote protocol paths
  EXPECT_TRUE(OSD_Path::IsAbsolutePath("https://www.server.org/file.gif"));
  EXPECT_TRUE(OSD_Path::IsRemoteProtocolPath("https://www.server.org/file.gif"));
  EXPECT_FALSE(OSD_Path::IsUnixPath("https://www.server.org/file.gif"));
  EXPECT_FALSE(OSD_Path::IsDosPath("https://www.server.org/file.gif"));

  // Test other protocols
  EXPECT_TRUE(OSD_Path::IsAbsolutePath("ftp://ftp.server.com/file.dat"));
  EXPECT_TRUE(OSD_Path::IsRemoteProtocolPath("ftp://ftp.server.com/file.dat"));

  EXPECT_TRUE(OSD_Path::IsAbsolutePath("http://example.com/path"));
  EXPECT_TRUE(OSD_Path::IsRemoteProtocolPath("http://example.com/path"));
}

TEST_F(OSD_PathTest, ContentProtocolPaths)
{
  // Test content protocol paths
  EXPECT_TRUE(OSD_Path::IsAbsolutePath("content://file.jpg"));
  EXPECT_TRUE(OSD_Path::IsRemoteProtocolPath("content://file.jpg"));
  EXPECT_TRUE(OSD_Path::IsContentProtocolPath("content://file.jpg"));
}

TEST_F(OSD_PathTest, UnixAbsolutePaths)
{
  // Test Unix absolute paths
  EXPECT_TRUE(OSD_Path::IsAbsolutePath("/home/username/file.txt"));
  EXPECT_TRUE(OSD_Path::IsUnixPath("/home/username/file.txt"));
  EXPECT_FALSE(OSD_Path::IsRelativePath("/home/username/file.txt"));
  EXPECT_FALSE(OSD_Path::IsDosPath("/home/username/file.txt"));

  // Test Unix root
  EXPECT_TRUE(OSD_Path::IsAbsolutePath("/"));
  EXPECT_TRUE(OSD_Path::IsUnixPath("/"));

  // Test single file on Unix
  EXPECT_TRUE(OSD_Path::IsAbsolutePath("/boot.bin"));
  EXPECT_TRUE(OSD_Path::IsUnixPath("/boot.bin"));
}

TEST_F(OSD_PathTest, RelativePaths)
{
  // Test relative paths with navigation
  EXPECT_TRUE(OSD_Path::IsRelativePath("./subfolder/../file.txt"));
  EXPECT_FALSE(OSD_Path::IsAbsolutePath("./subfolder/../file.txt"));

  EXPECT_TRUE(OSD_Path::IsRelativePath("../file.txt"));
  EXPECT_FALSE(OSD_Path::IsAbsolutePath("../file.txt"));

  // Test current directory
  EXPECT_TRUE(OSD_Path::IsRelativePath("."));
  EXPECT_FALSE(OSD_Path::IsAbsolutePath("."));

  // Test parent directory
  EXPECT_TRUE(OSD_Path::IsRelativePath(".."));
  EXPECT_FALSE(OSD_Path::IsAbsolutePath(".."));

  // Test simple relative path
  EXPECT_TRUE(OSD_Path::IsRelativePath("folder/file.txt"));
  EXPECT_FALSE(OSD_Path::IsAbsolutePath("folder/file.txt"));

  // Test simple filename
  EXPECT_TRUE(OSD_Path::IsRelativePath("file.txt"));
  EXPECT_FALSE(OSD_Path::IsAbsolutePath("file.txt"));
}

TEST_F(OSD_PathTest, FolderAndFileFromPath_UnixPaths)
{
  TCollection_AsciiString aFolder, aFileName;

  // Test Unix absolute path
  OSD_Path::FolderAndFileFromPath("/home/username/file.txt", aFolder, aFileName);
  EXPECT_STREQ("/home/username/", aFolder.ToCString());
  EXPECT_STREQ("file.txt", aFileName.ToCString());

  // Test Unix root file
  OSD_Path::FolderAndFileFromPath("/file.txt", aFolder, aFileName);
  EXPECT_STREQ("/", aFolder.ToCString());
  EXPECT_STREQ("file.txt", aFileName.ToCString());

  // Test Unix folder only (trailing slash)
  OSD_Path::FolderAndFileFromPath("/home/username/", aFolder, aFileName);
  EXPECT_STREQ("/home/username/", aFolder.ToCString());
  EXPECT_STREQ("", aFileName.ToCString());
}

TEST_F(OSD_PathTest, FolderAndFileFromPath_DosPaths)
{
  TCollection_AsciiString aFolder, aFileName;

  // Test DOS absolute path
  OSD_Path::FolderAndFileFromPath("C:\\Users\\John\\document.txt", aFolder, aFileName);
  EXPECT_STREQ("C:\\Users\\John\\", aFolder.ToCString());
  EXPECT_STREQ("document.txt", aFileName.ToCString());

  // Test DOS root file
  OSD_Path::FolderAndFileFromPath("C:\\file.txt", aFolder, aFileName);
  EXPECT_STREQ("C:\\", aFolder.ToCString());
  EXPECT_STREQ("file.txt", aFileName.ToCString());

  // Test DOS folder only (trailing backslash)
  OSD_Path::FolderAndFileFromPath("C:\\Program Files\\", aFolder, aFileName);
  EXPECT_STREQ("C:\\Program Files\\", aFolder.ToCString());
  EXPECT_STREQ("", aFileName.ToCString());
}

TEST_F(OSD_PathTest, FolderAndFileFromPath_RelativePaths)
{
  TCollection_AsciiString aFolder, aFileName;

  // Test relative path
  OSD_Path::FolderAndFileFromPath("folder/subfolder/file.txt", aFolder, aFileName);
  EXPECT_STREQ("folder/subfolder/", aFolder.ToCString());
  EXPECT_STREQ("file.txt", aFileName.ToCString());

  // Test relative with navigation
  OSD_Path::FolderAndFileFromPath("../folder/file.txt", aFolder, aFileName);
  EXPECT_STREQ("../folder/", aFolder.ToCString());
  EXPECT_STREQ("file.txt", aFileName.ToCString());

  // Test just filename
  OSD_Path::FolderAndFileFromPath("file.txt", aFolder, aFileName);
  EXPECT_STREQ("", aFolder.ToCString());
  EXPECT_STREQ("file.txt", aFileName.ToCString());
}

TEST_F(OSD_PathTest, FolderAndFileFromPath_ProtocolPaths)
{
  TCollection_AsciiString aFolder, aFileName;

  // Test HTTPS path
  OSD_Path::FolderAndFileFromPath("https://www.server.org/folder/file.gif", aFolder, aFileName);
  EXPECT_STREQ("https://www.server.org/folder/", aFolder.ToCString());
  EXPECT_STREQ("file.gif", aFileName.ToCString());

  // Test content protocol
  OSD_Path::FolderAndFileFromPath("content://path/file.jpg", aFolder, aFileName);
  EXPECT_STREQ("content://path/", aFolder.ToCString());
  EXPECT_STREQ("file.jpg", aFileName.ToCString());
}

TEST_F(OSD_PathTest, EdgeCases)
{
  TCollection_AsciiString aFolder, aFileName;

  // Test empty path
  OSD_Path::FolderAndFileFromPath("", aFolder, aFileName);
  EXPECT_STREQ("", aFolder.ToCString());
  EXPECT_STREQ("", aFileName.ToCString());

  // Test just separator
  OSD_Path::FolderAndFileFromPath("/", aFolder, aFileName);
  EXPECT_STREQ("/", aFolder.ToCString());
  EXPECT_STREQ("", aFileName.ToCString());

  OSD_Path::FolderAndFileFromPath("\\", aFolder, aFileName);
  EXPECT_STREQ("\\", aFolder.ToCString());
  EXPECT_STREQ("", aFileName.ToCString());

  // Test path with no file extension
  OSD_Path::FolderAndFileFromPath("/home/username/foldername", aFolder, aFileName);
  EXPECT_STREQ("/home/username/", aFolder.ToCString());
  EXPECT_STREQ("foldername", aFileName.ToCString());
}

TEST_F(OSD_PathTest, MixedSeparators)
{
  TCollection_AsciiString aFolder, aFileName;

  // Test mixed separators (this might happen in cross-platform scenarios)
  OSD_Path::FolderAndFileFromPath("C:/Users/John\\Documents/file.txt", aFolder, aFileName);
  // The exact behavior might depend on implementation, but it should handle this gracefully
  EXPECT_FALSE(aFolder.IsEmpty() || aFileName.IsEmpty());
}

TEST_F(OSD_PathTest, OCC310_TrekAndUpTrek)
{
  OSD_Path                aPath("/where/you/want/tmp/qwerty/tmp/");
  TCollection_AsciiString aTrek = aPath.Trek();

  // OSD_Path uses | as the internal portable trek separator on all platforms
  EXPECT_STREQ("|where|you|want|tmp|qwerty|tmp|", aTrek.ToCString());

  aPath.UpTrek();
  aTrek = aPath.Trek();

  EXPECT_STREQ("|where|you|want|tmp|qwerty|", aTrek.ToCString());
}

TEST_F(OSD_PathTest, OCC309_CurrentDirectoryAndUpTrek)
{
  OSD_Process             aProcess;
  OSD_Path                aPath = aProcess.CurrentDirectory();
  TCollection_AsciiString aSystemName1;
  aPath.SystemName(aSystemName1);
  EXPECT_FALSE(aSystemName1.IsEmpty());

  aPath.UpTrek();
  TCollection_AsciiString aSystemName2;
  aPath.SystemName(aSystemName2);
  EXPECT_FALSE(aSystemName2.IsEmpty());
  EXPECT_NE(aSystemName1, aSystemName2);
  EXPECT_LT(aSystemName2.Length(), aSystemName1.Length());
}

//==================================================================================================

TEST_F(OSD_PathTest, EmptyInput_DoesNotThrow)
{
  OSD_Path aPath;
  aPath.DownTrek("");
  EXPECT_TRUE(aPath.Trek().IsEmpty());
  aPath.RemoveATrek("bin");
  EXPECT_TRUE(aPath.Trek().IsEmpty());
  EXPECT_TRUE(OSD_Path::RelativePath("", "/usr/file.txt").IsEmpty());
  EXPECT_TRUE(OSD_Path::RelativePath("/usr", "").IsEmpty());
  EXPECT_STREQ("/usr/", OSD_Path::AbsolutePath("/usr", "").ToCString());
}

TEST_F(OSD_PathTest, FClassesBuc_60944_DotDotPathSystemName)
{
  // fclasses/buc60944: portable conversion must preserve a relative dot-dot path.
  const TCollection_AsciiString anInput("../../..");
  OSD_Path                      aPath(anInput);
  TCollection_AsciiString       aSystemName;
  aPath.SystemName(aSystemName);
  EXPECT_EQ(aSystemName, anInput);
}

// fclasses/bugs/bug710: checking an OSD file with an empty path must not raise.
TEST(OSD_FileTest, FClassesBug_710_EmptyFilePathDoesNotThrow)
{
  const TCollection_AsciiString anEmptyPath;
  EXPECT_NO_THROW({
    OSD_File aFile(anEmptyPath);
    (void)aFile.Exists();
  });
}

//=================================================================================================
// Validation Tests
//=================================================================================================
