# Use a base image with build essentials and CMake
FROM ubuntu:oracular

# Install necessary dependencies
RUN apt update && apt install -y \
    build-essential \
    cmake \
    wget \
    gnupg2 \
    software-properties-common \
    libglu1-mesa \
    qt6-base-dev \
    qt6-declarative-dev \
    qt6-remoteobjects-dev \
    qt6-websockets-dev \
    qt6-networkauth-dev \
    qt6-connectivity-dev \
    zlib1g \
    zlib1g-dev \
    && apt clean && rm -rf /var/lib/apt/lists/*

# Set the working directory inside the container
WORKDIR /app

# Copy the CMake project files
COPY . /app

# Build the application
RUN cmake -S. -Bbuild && \
    cmake --build build

# Specify the command to run your application
CMD ["/app/build/ctsServer"]
