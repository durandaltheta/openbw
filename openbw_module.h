#ifndef OPENBW_MODULE_H
#define OPENBW_MODULE_H

#include "bwgame.h"
#include <hce/module.hpp>
#include <hce/channel.hpp>
#include <string>
#include <functional>

namespace bwgame {

// Host-supplied context for hce::module::import() / openbw_module::start().
// Strings are not owned by the module.
struct openbw_module_context {
	const char* data_path = nullptr;     // path to arr/ data files
	const char* map_path = nullptr;      // .scm / .scx to load (optional)
	int frames = 0;                      // frames to simulate (0 = load only)
	bool initial_processing = true;

	// Optional per-frame hook. Called on the main worker after each frame.
	// Return false to stop early.
	std::function<bool(game_player&)> on_frame;
};

// OpenBW simulation packaged as an hce::module.
// Owns the game_player (and therefore the hce_context / main_wkr).
// start() initializes, loads the map, and drives the cooperative frame loop.
struct openbw_module : hce::module {
	openbw_module() = default;
	virtual ~openbw_module() = default;

	game_player& player() { return player_; }
	const game_player& player() const { return player_; }

	hce::co<int> start(void* context) override {
		if (!context) co_return 1;
		auto* ctx = static_cast<openbw_module_context*>(context);
		if (!ctx->data_path) co_return 2;

		player_.init(ctx->data_path);
		if (ctx->map_path) {
			player_.load_map_file(ctx->map_path, ctx->initial_processing);
		}

		auto& hce = player_.context();
		for (int i = 0; i < ctx->frames; ++i) {
			// Schedule the full frame (pathfinder / bullet compute phases run
			// on the threadpool inside next_frame; apply stays on main_wkr).
			co_await hce.main_wkr.schedule(player_.funcs().next_frame(hce));
			if (ctx->on_frame && !ctx->on_frame(player_)) break;
		}
		co_return 0;
	}

private:
	game_player player_;
};

} // namespace bwgame

#endif
