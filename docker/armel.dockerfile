FROM ev3dev/debian-trixie-cross

RUN sudo apt-get update && \
    DEBIAN_FRONTEND=noninteractive sudo apt-get install --yes --no-install-recommends \
        gobject-introspection:armel \
        libfontconfig-dev:armel \
        libfreetype-dev:armel \
        libgirepository1.0-dev:armel \
        libglib2.0-dev:armel \
        libgudev-1.0-dev:armel \
        libinput-dev:armel \
        libjpeg-dev:armel \
        libpng-dev:armel \
        libudev-dev:armel \
        libxkbcommon-dev:armel \
        valac
