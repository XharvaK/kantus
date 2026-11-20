#pragma once

/* MSVC build of LAME uses configMS.h. This shim lets the sources keep their
   normal "#include <config.h>" path without editing third_party/lame. */
#include "configMS.h"
