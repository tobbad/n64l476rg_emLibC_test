#!/bin/bash
# Schreibt Core/Src/githash.c und Core/Inc/githash.h aus dem Git-Zustand.
# Wird als Pre-Build-Schritt aufgerufen (Debug/makefile, Release/makefile,
# CMake-Target "githash").
set -uo pipefail

# Vom Arbeitsverzeichnis unabhaengig: CubeIDE ruft das Skript aus Debug/ bzw.
# Release/ auf, von Hand laeuft es im Projektwurzel -- beides muss dieselben
# Dateien treffen und dieselben Submodulpfade liefern.
ROOT="$(git rev-parse --show-toplevel)" || exit 1
OUT_C="${ROOT}/Core/Src/githash.c"
OUT_H="${ROOT}/Core/Inc/githash.h"
cd "${ROOT}" || exit 1

# Anfuehrungszeichen und Backslashes maskieren -- die Werte landen unveraendert
# in C-String-Literalen, ein Tagname mit " wuerde die Datei sonst zerreissen.
esc() { printf '%s' "$1" | sed 's/\\/\\\\/g; s/"/\\"/g'; }

GIT_HASH="$(git rev-parse HEAD 2>/dev/null || echo unknown)"
GIT_TAG="$(git describe --tags --abbrev=0 2>/dev/null)"
GIT_TAG_DATE="$(git for-each-ref --format='%(taggerdate:iso8601)' "refs/tags/${GIT_TAG}" 2>/dev/null)"
# ^{commit} dereferenziert ein annotiertes Tag auf seinen Commit. Ohne das gibt
# "git show <tag>" das komplette Tag-Objekt aus (Tagger, Message, mehrzeilig),
# und die Zeilen landen mitten im String-Literal -- githash.c uebersetzt nicht.
GIT_COMMIT_DATE="$(git show -s --format='%cd' --date=format:'%Y-%m-%d %H:%M:%S' "${GIT_TAG}^{commit}" 2>/dev/null)"

# "*" wenn der Arbeitsbaum vom HEAD abweicht (Submodule ausgenommen).
git diff --quiet --ignore-submodules HEAD 2>/dev/null
[ $? -eq 1 ] && REPO_STATE="*" || REPO_STATE=""

# Eine Zeile, Felder durch Leerzeichen getrennt: genau so parst
# git_submodule_next() in Core/Src/main.c den String. Statuszeichen und
# "lib/"-Praefix fallen weg, unabhaengig vom Arbeitsverzeichnis.
SUBMODULES="$(git submodule status --recursive |
              sed 's/^[-+U ]//; s#^\([0-9a-f]*\) lib/#\1 #' | tr '\n' ' ' |
              sed 's/[[:space:]]\{1,\}/ /g; s/^ //; s/ $//')"

{
  echo "/* Erzeugt von preBuildScript.sh -- nicht von Hand aendern. */"
  echo "#include \"githash.h\""
  echo
  printf 'const char* git_hash        = "%s";\n' "$(esc "${GIT_HASH}")"
  printf 'const char* git_tag         = "%s";\n' "$(esc "${GIT_TAG}")"
  printf 'const char* git_tag_date    = "%s";\n' "$(esc "${GIT_TAG_DATE}")"
  printf 'const char* git_commit_date = "%s";\n' "$(esc "${GIT_COMMIT_DATE}")"
  printf 'const char* repo_state      = "%s";\n' "$(esc "${REPO_STATE}")"
  printf 'const char* git_submodules  = "%s";\n' "$(esc "${SUBMODULES}")"
} > "${OUT_C}"

# Kein date() im Header: das aenderte ihn taeglich und loeste jeden Tag einen
# Rebuild aller Uebersetzungseinheiten aus, die githash.h einbinden.
{
  echo "/* githash.h -- erzeugt von preBuildScript.sh, nicht von Hand aendern. */"
echo "#ifndef INC_GITHASH_H_"
echo "#define INC_GITHASH_H_"
echo
echo "extern const char* git_hash;"
echo "extern const char* git_tag;"
echo "extern const char* git_tag_date;"
echo "extern const char* git_commit_date;"
echo "extern const char* git_submodules;"
echo "extern const char* repo_state;"
echo
echo "#endif /* INC_GITHASH_H_ */"
} > "${OUT_H}"

echo "githash: ${GIT_TAG:-<kein Tag>} ${GIT_HASH:0:7}${REPO_STATE}"
