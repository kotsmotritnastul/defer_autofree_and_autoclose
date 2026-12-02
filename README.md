# defer.h

A simple, stb-style single-header library which adds a compile-time defer block and autofree attribute to C/C++.

## Autofree

```c
{
    autofree int* i = malloc(sizeof(int));
    printf("%d\n", i);
    // i is freed here
}
```

## Autoclose

```c
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#define DEFER_IMPL
#include "defer.h"

int main() {
  char *path_to_file = "/tmp/tmp.txt";
  autoclose_file_by_path FILE *f = fopen(path_to_file, "w");
  if (!f) {
    perror("fopen failed");
    return 1;
  }
  fprintf(f, "test string\n");
  fflush(f);

  autoclose_file_by_fd int fd = open(path_to_file, O_RDONLY);
  if (fd < 0) {
    perror("open failed");
    return 1;
  }

  struct stat file_stat;
  stat(path_to_file, &file_stat);

  autofree char *buf = malloc(file_stat.st_size + 1);
  if (read(fd, buf, file_stat.st_size) == -1) {
    perror("syscall read() couldnt read file");
    return 1;
  }
  buf[file_stat.st_size] = '\0';
  printf("Contents of the file: %s", buf);

  return 0;
}
```

## Defer

```c
{
    struct MyStruct* s = MyStruct_create();
    defer({
        MyStruct_destroy(s);
    });

    printf("%p\d", s);
    // s is freed here using MyStruct_destroy
}
```

## Including the header

All info can be found in the header file, but to summarize:

Do this:
```c
#define DEFER_IMPL
```
before you include this file in *one* C or C++ file to create the implementation.

i.e. it should look like this:

```c
#include ...
#include ...
#include ...
#define DEFER_IMPL
#include "defer.h"
```

## License

Licesed under MIT license, do what you want with it.

