# Use the official Ubuntu LTS base image
FROM ubuntu:22.04

# Set environment variables to prevent interactive prompts
ENV DEBIAN_FRONTEND=noninteractive

# Install required packages (gcc, make, coreutils for dd)
RUN apt-get update && \
    apt-get install -y build-essential coreutils && \
    apt-get clean && rm -rf /var/lib/apt/lists/*

# Set the working directory inside the container
WORKDIR /app

# Copy all project files into the container
COPY . .

# Build the project using Makefile
RUN make build

# Default command to run your executable
CMD ["./EE442_2375434_PA2.out"]
