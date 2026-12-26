#pragma once
#include <string>
/// The author's form, written to from the FEEDBACK window. Only `send` goes to the internet.
namespace feedbackpost {
struct Note { std::string kind, message, contact, version; };
void send(const Note& n);
int state();   // 0 nothing, 1 on its way, 2 received, 3 no answer
void seen();   // the answer was shown
}
