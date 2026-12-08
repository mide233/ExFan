# Reuse the librmcs development image (ARM GNU toolchain, CMake, Ninja,
# clangd, Python and Node) and add pyOCD to flash and debug the AIR001
# (PY32F030) over CMSIS-DAP, which is not part of the base image.
FROM mide233/librmcs-develop:latest

USER root
RUN pip3 install --no-cache-dir --break-system-packages pyocd==0.46.1
USER ubuntu
RUN pyocd pack install py32f030x6
