# Ubuntu 26.04 only packages a pre-release GCC 16 snapshot (16.0.1), so take the
# released toolchain from the official gcc image. It is self-contained (gmp/mpfr/mpc
# are built in-tree) and relocatable, so it is copied to its own prefix under /opt.
ARG GCC_VERSION=16.2.0
FROM gcc:${GCC_VERSION} AS gcc

FROM ubuntu:26.04

ARG USERNAME=vscode
ARG GCC_VERSION

ENV DEBIAN_FRONTEND=noninteractive

RUN if [ -f /etc/dpkg/dpkg.cfg.d/excludes ]; then \
        sed -i '\#^path-exclude=/usr/share/man/#d' /etc/dpkg/dpkg.cfg.d/excludes; \
    fi \
    && apt-get update \
    && apt-get install -y --no-install-recommends \
        build-essential \
        bubblewrap \
        ca-certificates \
        catch2 \
        clang \
        clangd-22 \
        clang-format-22 \
        clang-tools \
        clang-tidy-22 \
        cmake \
        curl \
        g++ \
        g++-16 \
        gcc \
        gdb \
        git \
        hyperfine \
        lld \
        lldb \
        linux-tools-common \
        linux-tools-generic \
        less \
        make \
        man-db \
        manpages \
        manpages-dev \
        ninja-build \
        openssh-client \
        nodejs \
        npm \
        pkg-config \
        python3 \
        socat \
        sudo \
        time \
        valgrind \
        libbenchmark-dev \
    && if dpkg-divert --list /usr/bin/man | grep -q '/usr/bin/man'; then \
        if [ -e /usr/bin/man ] && [ -e /usr/bin/man.REAL ]; then \
            rm -f /usr/bin/man; \
        fi; \
        dpkg-divert --rename --remove /usr/bin/man; \
    fi \
    && mandb -c \
    && rm -rf /var/lib/apt/lists/*

# Install released GCC ${GCC_VERSION} and make it the default toolchain
# (gcc/g++/cc/c++/cpp/gcov). Reflection needs GCC 16+.
# The slave for /usr/bin/cpp is named "cpp-bin" because "cpp" is already a master
# alternative (/lib/cpp). Its lib64 is registered with the loader so binaries get the
# matching libstdc++ at runtime.
COPY --from=gcc /usr/local/ /opt/gcc-${GCC_VERSION}/
RUN GCC_HOME=/opt/gcc-${GCC_VERSION} \
    && echo "${GCC_HOME}/lib64" > /etc/ld.so.conf.d/000-gcc-${GCC_VERSION}.conf \
    && ldconfig \
    && update-alternatives --force --install /usr/bin/gcc gcc "${GCC_HOME}/bin/gcc" 200 \
        --slave /usr/bin/g++ g++ "${GCC_HOME}/bin/g++" \
        --slave /usr/bin/cpp cpp-bin "${GCC_HOME}/bin/cpp" \
        --slave /usr/bin/gcov gcov "${GCC_HOME}/bin/gcov" \
        --slave /usr/bin/gcc-ar gcc-ar "${GCC_HOME}/bin/gcc-ar" \
        --slave /usr/bin/gcc-nm gcc-nm "${GCC_HOME}/bin/gcc-nm" \
        --slave /usr/bin/gcc-ranlib gcc-ranlib "${GCC_HOME}/bin/gcc-ranlib" \
    && update-alternatives --install /usr/bin/cc cc /usr/bin/gcc 200 \
    && update-alternatives --install /usr/bin/c++ c++ /usr/bin/g++ 200 \
    && update-alternatives --set cc /usr/bin/gcc \
    && update-alternatives --set c++ /usr/bin/g++ \
    && g++ --version | head -1 | grep -qF " ${GCC_VERSION}"

ENV CC=/usr/bin/gcc \
    CXX=/usr/bin/g++

RUN npm install -g @anthropic-ai/claude-code

RUN git config --system --add safe.directory /home/vscode/.ai-memories \
    && git config --system --add safe.directory /workspace/nasdaq_itch

COPY devcontainer-entrypoint /usr/local/bin/devcontainer-entrypoint
RUN chmod +x /usr/local/bin/devcontainer-entrypoint

RUN useradd --create-home --shell /bin/bash "${USERNAME}" \
    && echo "${USERNAME} ALL=(ALL) NOPASSWD:ALL" > "/etc/sudoers.d/${USERNAME}" \
    && chmod 0440 "/etc/sudoers.d/${USERNAME}" \
    && mkdir -p "/home/${USERNAME}/.claude" \
    && chown "${USERNAME}:${USERNAME}" "/home/${USERNAME}/.claude"

WORKDIR /workspace/nasdaq_itch
