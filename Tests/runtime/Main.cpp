#include "Harness.h"

void RunUIBehavior();
void RunFieldsBehavior();
void RunTextBehavior();

int main()
{
	RunUIBehavior();
	RunFieldsBehavior();
	RunTextBehavior();
	const auto failures = kit_tests::g_failures;
	std::printf(failures == 0 ? "kit behavior: all checks passed\n" : "kit behavior: %d checks failed\n", failures);
	return failures == 0 ? 0 : 1;
}
