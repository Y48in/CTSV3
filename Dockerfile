# Use a base image with build essentials and CMake
FROM ubuntu:22.04

# Install necessary dependencies
RUN apt update && apt install -y \
    build-essential \
    cmake \
    wget \
    gnupg2 \
    software-properties-common \
    libglu1-mesa \
    qtbase5-dev \
    qt6-base-dev \
    libfontconfig1 \
    libxcb-xinerama0 \
    libxrender1 \
    libxi6 \
    libxkbcommon-x11-dev \
    libpulse-dev \
    && apt clean && rm -rf /var/lib/apt/lists/*

# Set the working directory inside the container
WORKDIR /app

# Copy the CMake project files
COPY . /app

# Build the application
RUN cmake -S. -Bbuild && \
    cmake --build build

# Specify the command to run your application
CMD ["/app/build/appCTS"]

