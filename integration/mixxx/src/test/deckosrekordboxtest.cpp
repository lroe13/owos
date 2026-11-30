#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <sstream>
#include <rekordbox_pdb.h>
#include "library/rekordbox/rekordboxfeature.h"
#include "test/mixxxtest.h"

namespace {
class DeckOSRekordboxTest : public MixxxTest {};

TEST_F(DeckOSRekordboxTest, SourceEntryRequiresContainedRegularLegacyExport) {
    QTemporaryDir source;
    ASSERT_TRUE(source.isValid());
    EXPECT_TRUE(RekordboxFeature::validatedDeckOSRoot(source.path()).isEmpty());
    ASSERT_TRUE(QDir(source.path()).mkpath("PIONEER/rekordbox"));
    QFile exportFile(source.filePath("PIONEER/rekordbox/export.pdb"));
    ASSERT_TRUE(exportFile.open(QIODevice::WriteOnly));
    exportFile.write("synthetic-invalid");
    exportFile.close();
    // Presence permits a native parse attempt; it does not assert file compatibility.
    EXPECT_EQ(RekordboxFeature::validatedDeckOSRoot(source.path()),
            QFileInfo(source.path()).canonicalFilePath());
    ASSERT_TRUE(exportFile.remove());
    ASSERT_TRUE(QDir().mkdir(exportFile.fileName()));
    EXPECT_TRUE(RekordboxFeature::validatedDeckOSRoot(source.path()).isEmpty());
}

TEST_F(DeckOSRekordboxTest, SymlinkOutsideMountedRootIsRejected) {
    QTemporaryDir source;
    QTemporaryDir outside;
    ASSERT_TRUE(source.isValid());
    ASSERT_TRUE(outside.isValid());
    ASSERT_TRUE(QDir(source.path()).mkpath("PIONEER/rekordbox"));
    QFile exportFile(outside.filePath("export.pdb"));
    ASSERT_TRUE(exportFile.open(QIODevice::WriteOnly));
    exportFile.write("synthetic-invalid");
    exportFile.close();
    ASSERT_TRUE(QFile::link(exportFile.fileName(), source.filePath("PIONEER/rekordbox/export.pdb")));
    EXPECT_TRUE(RekordboxFeature::validatedDeckOSRoot(source.path()).isEmpty());
}

TEST_F(DeckOSRekordboxTest, ExistingGeneratedParserRejectsTruncatedSyntheticInput) {
    std::istringstream input("bad");
    kaitai::kstream stream(&input);
    EXPECT_THROW({ rekordbox_pdb_t parsed(&stream); }, std::exception);
}
} // namespace
