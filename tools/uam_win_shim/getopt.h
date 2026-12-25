/* smwos-nx: minimal getopt_long for uam's main.cpp on the MSVC target (build-only shim). Handles "--name value",
   "--name=value", "-x value" and "-xvalue". */
#pragma once
#include <string.h>
#define no_argument 0
#define required_argument 1
struct option { const char *name; int has_arg; int *flag; int val; };
static char *optarg = 0;
static int optind = 1;
static inline int getopt_long(int argc, char *const argv[], const char *shortopts, const struct option *longopts,
                              int *longindex) {
  optarg = 0;
  if (optind >= argc) return -1;
  char *a = argv[optind];
  if (a[0] != '-' || a[1] == 0) return -1;
  if (a[1] == '-') {
    if (a[2] == 0) { ++optind; return -1; }
    const char *name = a + 2; const char *eq = strchr(name, '=');
    size_t n = eq ? (size_t)(eq - name) : strlen(name);
    for (int i = 0; longopts[i].name; ++i) {
      if (strlen(longopts[i].name) == n && !strncmp(longopts[i].name, name, n)) {
        if (longindex) *longindex = i;
        ++optind;
        if (longopts[i].has_arg == required_argument) {
          if (eq) optarg = (char *)eq + 1;
          else if (optind < argc) optarg = argv[optind++];
          else return '?';
        }
        return longopts[i].val;
      }
    }
    ++optind; return '?';
  }
  const char *p = strchr(shortopts, a[1]);
  ++optind;
  if (!p) return '?';
  if (p[1] == ':') {
    if (a[2]) optarg = a + 2;
    else if (optind < argc) optarg = argv[optind++];
    else return '?';
  }
  return a[1];
}
