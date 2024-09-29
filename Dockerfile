# Use a base image with build essentials and CMake
FROM ubuntu:22.04

#ENV QT_VERSION=6.6.2 # Replace with the desired Qt version
# Install necessary dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    wget \
    gnupg2 \
    software-properties-common \
    libgl1-mesa-dev \
    libxkbcommon-x11-dev \
    && rm -rf /var/lib/apt/lists/*

# Install Qt
#RUN wget https://download.qt.io/archive/qt/${QT_VERSION%.*}/${QT_VERSION}/qt-opensource-linux-x64-${QT_VERSION}.run && \
#    chmod +x qt-opensource-linux-x64-${QT_VERSION}.run && \
#    ./qt-opensource-linux-x64-${QT_VERSION}.run --script --verbose && \
#    rm qt-opensource-linux-x64-${QT_VERSION}.run

# Set up environment variables for Qt
#ENV QT_PATH=/opt/Qt/${QT_VERSION}/gcc_64
#ENV PATH=$QT_PATH/bin:$PATH
#ENV LD_LIBRARY_PATH=$QT_PATH/lib:$LD_LIBRARY_PATH

# Clean up
RUN apt-get clean && rm -rf /var/lib/apt/lists/*

# Set the working directory inside the container
WORKDIR /app

# Copy the CMake project files
COPY . /app

# Build the application
RUN cmake . && make

# Specify the command to run your application
CMD ["./your_executable_name"]

