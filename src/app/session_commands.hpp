#pragma once

// Perintah /new dan /session.

#include "app/chat_session.hpp"
#include "memory/memory.hpp"

#include <functional>
#include <iosfwd>
#include <string>

// Pertanyaan y/N. Kosong = antarmuka ini tidak bisa menghapus sesi lewat perintah.
using ConfirmFn = std::function<bool(const std::string&)>;

bool handle_session_command(const std::string& line, Memory& memory, ChatSession& session,
                            std::ostream& out, const ConfirmFn& confirm);