# syntax=docker/dockerfile:1.7
# Commit image for warzone2100: fuzzes lib/wzmaplib (map packages, game.map, object files,
# map scripts, level files) and the VP9 bitstream helpers.
FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
ARG SOURCE_DATE_EPOCH
ARG SANITIZER_FLAGS
ARG COVERAGE_FLAGS=
ARG MAYHEM_JOBS=

# libzip for wzmaplib's ZipIOProvider (Debian's libzip CMake config also wants the zip tools).
USER root
RUN [ -n "$SOURCE_DATE_EPOCH" ] && repro-sources-list.sh || true ; \
    apt-get update && apt-get install -yq --no-install-recommends \
        libzip-dev zipcmp zipmerge ziptool zlib1g-dev libbz2-dev \
 && rm -rf /var/lib/apt/lists/*

# quickjs-wz: a git submodule of upstream (3rdparty/quickjs-wz) that the CI checkout does not
# populate. Cached at the commit upstream pins, so build.sh never fetches it (SPEC §6.2 item 19).
ARG QUICKJS_WZ_COMMIT=71b5c85857cf08c098d807130be468d7072eb991
ARG QUICKJS_WZ_SHA256=61cf74da6a58cc53772b2798120c2f1406d7bee89e4b89cda4785441f3a1ec29
RUN d=/opt/toolchains/deps/quickjs-wz && mkdir -p "$d/src" \
 && curl -fsSL -o /tmp/qjs.tgz https://github.com/Warzone2100/quickjs-wz/archive/${QUICKJS_WZ_COMMIT}.tar.gz \
 && echo "${QUICKJS_WZ_SHA256}  /tmp/qjs.tgz" | sha256sum -c - \
 && tar -xzf /tmp/qjs.tgz --strip-components=1 -C "$d/src" \
 && rm -f /tmp/qjs.tgz && chmod -R a+rX,go-w "$d"

USER mayhem
WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

RUN if [ -x /opt/mayhem/ccache/prefill ]; then /opt/mayhem/ccache/prefill bash mayhem/build.sh; \
    else bash mayhem/build.sh; fi

RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem
