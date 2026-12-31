#pragma once
#include <stdio.h>
#define ANDROID_LOG_INFO 4
#define __android_log_print(p,t,...) (printf(__VA_ARGS__),printf("\n"),fflush(stdout))
