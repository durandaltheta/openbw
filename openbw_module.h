#ifndef OPENBW_MODULE_H
#define OPENBW_MODULE_H

#include "bwgame.h"
#include <hce/module.hpp>
#include <hce/channel.hpp>
#include <string>
#include <functional>
#include <variant>

namespace bwgame {

struct cmd_next_frame {};
struct cmd_load_map { std::string path; bool initial_processing = true; };
struct cmd_stop {};
using command = std::variant<cmd_next_frame, cmd_load_map, cmd_stop>;

struct evt_frame_done { int frame = 0; };
struct evt_map_loaded {};
struct evt_error { std::string message; };
struct evt_stopped {};
using event = std::variant<evt_frame_done, evt_map_loaded, evt_error, evt_stopped>;

struct openbw_module_context {
	const char* data_path = nullptr;
	const char* map_path = nullptr;
	bool initial_processing = true;
	hce::chan<command> cmd;
	hce::chan<event> evt;
};

struct openbw_module : hce::module {
	openbw_module() = default;
	virtual ~openbw_module() = default;

	game_player& player() { return player_; }
	const game_player& player() const { return player_; }

	hce::co<int> start(void* context) override {
		if (!context) co_return 1;
		auto* ctx = static_cast<openbw_module_context*>(context);
		if (!ctx->data_path || !ctx->cmd || !ctx->evt) co_return 2;

		player_.init(ctx->data_path);
		if (ctx->map_path) {
			player_.load_map_file(ctx->map_path, ctx->initial_processing);
			co_await ctx->evt.send(evt_map_loaded{});
		}

		auto& hce = player_.context();
		while (true) {
			command c;
			co_await ctx->cmd.recv(c);
			if (std::holds_alternative<cmd_stop>(c)) {
				co_await ctx->evt.send(evt_stopped{});
				break;
			}
			if (std::holds_alternative<cmd_load_map>(c)) {
				auto& lm = std::get<cmd_load_map>(c);
				player_.load_map_file(lm.path, lm.initial_processing);
				co_await ctx->evt.send(evt_map_loaded{});
				continue;
			}
			if (std::holds_alternative<cmd_next_frame>(c)) {
				co_await hce.main_wkr.schedule(player_.funcs().next_frame(hce));
				co_await ctx->evt.send(evt_frame_done{ player_.st().current_frame });
				continue;
			}
		}
		co_return 0;
	}

private:
	game_player player_;
};

} // namespace bwgame

#endif
