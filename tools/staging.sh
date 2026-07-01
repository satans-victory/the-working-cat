# Sourced by the build scripts (expects ROOT to be set).
#
# SwiftPM picks up the "._*" metadata files macOS writes on exFAT/FAT drives and
# cannot keep its symlinks there, so Swift builds run from a clean copy of the
# sources in a temporary folder. Sets WORK, SRC and SCRATCH.
WORK="${WORKINGCAT_WORK:-${TMPDIR:-/tmp}/workingcat}"
WORK="${WORK%/}"
SRC="$WORK/src"
SCRATCH="$WORK/build"
mkdir -p "$SRC"
rsync -a --delete \
    --exclude '._*' --exclude '.DS_Store' --exclude '.git/' \
    --exclude '.build/' --exclude 'build/' --exclude 'dist/' \
    "$ROOT/" "$SRC/"
