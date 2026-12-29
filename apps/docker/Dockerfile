# Build and runtime image for Cataclysm Preservation Project TrinityCore (4.3.4).
ARG UBUNTU_VERSION=22.04

FROM ubuntu:${UBUNTU_VERSION} AS builder

ENV DEBIAN_FRONTEND=noninteractive
ARG BUILD_JOBS

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        build-essential cmake ninja-build git ca-certificates \
        libboost-all-dev libssl-dev libmysqlclient-dev \
        zlib1g-dev libbz2-dev liblzma-dev libreadline-dev libncurses-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /trinity/src
COPY . .

WORKDIR /build
RUN cmake /trinity/src -G Ninja \
        -DCMAKE_INSTALL_PREFIX=/trinity \
        -DCONF_DIR=/trinity/etc \
        -DCMAKE_BUILD_TYPE=Release \
        -DSERVERS=1 \
        -DSCRIPTS=static \
        -DTOOLS=1 \
        -DUSE_COREPCH=1 \
        -DUSE_SCRIPTPCH=1 \
        -DWITH_WARNINGS=0 \
        -DWITH_COREDEBUG=0 \
        -DBUILD_TESTING=0 \
    && cmake --build . -j "${BUILD_JOBS:-$(nproc)}" \
    && cmake --install . \
    && mkdir -p /trinity/ref/etc \
    && cp /trinity/etc/*.conf.dist /trinity/ref/etc/

FROM ubuntu:${UBUNTU_VERSION} AS runtime

ENV DEBIAN_FRONTEND=noninteractive
ENV PATH="/trinity/bin:${PATH}"
ARG USER_ID=1000
ARG GROUP_ID=1000

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        ca-certificates tzdata \
        libboost-filesystem1.74.0 libboost-thread1.74.0 \
        libboost-program-options1.74.0 libboost-regex1.74.0 \
        libboost-locale1.74.0 libboost-system1.74.0 \
        libmysqlclient21 libssl3 libreadline8 libncurses6 \
        zlib1g libbz2-1.0 liblzma5 libicu70 \
        mysql-client \
    && rm -rf /var/lib/apt/lists/*

RUN userdel --remove ubuntu 2>/dev/null || true; \
    groupdel ubuntu 2>/dev/null || true; \
    groupadd --gid "${GROUP_ID}" trinity \
    && useradd --uid "${USER_ID}" --gid "${GROUP_ID}" --create-home --shell /bin/bash trinity

COPY --from=builder /trinity/bin /trinity/bin
COPY --from=builder /trinity/etc /trinity/etc
COPY --from=builder /trinity/ref /trinity/ref
COPY --chown=trinity:trinity --chmod=755 apps/docker/entrypoint.sh /trinity/entrypoint.sh
COPY --chown=trinity:trinity --chmod=755 apps/docker/extract-data.sh /trinity/extract-data.sh

RUN mkdir -p /trinity/logs /trinity/data /trinity/src \
    && chown -R trinity:trinity /trinity

USER trinity
WORKDIR /trinity

ENTRYPOINT ["/trinity/entrypoint.sh"]
