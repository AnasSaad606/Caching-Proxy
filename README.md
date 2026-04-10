# Caching Proxy

A CLI-based caching proxy server built in C++ that forwards requests to an origin server and caches responses in memory.

> Project from [roadmap.sh](https://roadmap.sh/projects/caching-server)

## How It Works

```
curl → Proxy (your port) → Origin Server
              ↓
         Cache (RAM)
```

- First request → fetches from origin, stores in cache **(MISS)**
- Same request again → returns from cache directly **(HIT)**
- `--clear-cache` → clears all cached responses

## Features

- Supports HTTP and HTTPS origins
- In-memory key-value cache (URL → response)
- `X-Cache: HIT` / `X-Cache: MISS` response headers
- 5-second timeout on origin requests
- Cache clear via separate command

## Requirements

- Windows (uses Winsock)
- MSYS2 with GCC
- libcurl (`mingw-w64-ucrt-x86_64-curl`)

## Installation

**1. Install MSYS2** from https://www.msys2.org

**2. Install GCC and libcurl** in MSYS2 UCRT64 terminal:
```bash
pacman -S mingw-w64-ucrt-x86_64-gcc
pacman -S mingw-w64-ucrt-x86_64-curl
```

**3. Add to System PATH:**
```
C:\msys64\ucrt64\bin
```

## Build

```bash
g++ main.cpp -o main -lws2_32 -lcurl
```

## Usage

**Start the proxy:**
```bash
./main --port <number> --origin <url>
```

**Example:**
```bash
./main --port 9090 --origin http://dummyjson.com
```

**Clear the cache:**
```bash
./main --clear-cache
```

## Sample Output

```
Starting proxy on port 9090
Forwarding to: http://dummyjson.com
Listening on port 9090
Client connected!
URL requested: /products
Cache MISS: /products
Response received, size: 44090 bytes
Stored in cache: /products
Response sent to client

Client connected!
URL requested: /products
Cache HIT: /products
Response sent from cache
```

## Testing

```bash
# First request - MISS
curl.exe http://localhost:9090/products

# Second request - HIT
curl.exe http://localhost:9090/products

# Clear cache
./main --clear-cache

# After clear - MISS again
curl.exe http://localhost:9090/products
```

## Notes

- Cache is stored in RAM and is cleared when the proxy stops
- HTTPS origins require the network to allow outbound HTTPS connections
- `--clear-cache` works by creating a `clear.txt` file that the proxy detects on the next request
- If HTTPS fails, update the `CURLOPT_CAINFO` path in `main.cpp` to match your `ca-bundle.crt` location. Find it by running in MSYS2:
  ```bash
  find / -name "ca-bundle.crt" 2>/dev/null
  ```
