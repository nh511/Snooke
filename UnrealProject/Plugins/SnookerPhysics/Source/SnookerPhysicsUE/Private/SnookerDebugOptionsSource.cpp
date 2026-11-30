// Compile the repository's original parser. Never duplicate a core implementation in the Plugin.
#include "CoreMinimal.h"
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
#include "Validation/DebugOptions.cpp"
#endif
