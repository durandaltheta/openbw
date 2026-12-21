#include "openbw_module.h"

// Shared-library entry points required by hce::module::import().
extern "C" void* hce_module_create() {
	return new bwgame::openbw_module;
}

extern "C" void hce_module_destroy(void* m) {
	delete static_cast<bwgame::openbw_module*>(m);
}
