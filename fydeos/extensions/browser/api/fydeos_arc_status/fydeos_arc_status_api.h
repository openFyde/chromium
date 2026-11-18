#ifndef _FYDEOS_EXTENSIONS_FYDEOS_ARC_STATUS_FYDEOS_ARC_STATUS_API_H_
#define _FYDEOS_EXTENSIONS_FYDEOS_ARC_STATUS_FYDEOS_ARC_STATUS_API_H_

#include "extensions/browser/extension_function.h"
#include "extensions/browser/extension_function_histogram_value.h"

namespace extensions {

  class FydeosArcStatusGetFunction: public ExtensionFunction {
    ~FydeosArcStatusGetFunction() override {}
    ResponseAction Run() override;
    DECLARE_EXTENSION_FUNCTION("fydeosArcStatus.get", FYDEOS_ARC_STATUS_GET)
  };

}
#endif // _FYDEOS_EXTENSIONS_FYDEOS_ARC_STATUS_FYDEOS_ARC_STATUS_API_H_
