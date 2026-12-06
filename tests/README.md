Host-only C++ mock regression suite. From the project directory (Linux, C++17):

```
cd tests
g++ -std=c++17 -Imock check.cpp -o check
./check
```

This does not compile for ESP32 or test real peripherals. The test binary and its generated JSON files are not included.
