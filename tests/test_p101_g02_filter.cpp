#include <cstdio>
#include "g02_pramana_corpus_filter.hpp"
using namespace tr::gluttony;
int main() {
  int pass = 0;
  DedupFilter16 d; CorpusStats st;
  DistillSample ok{2u, 0u, 910u, 350u, 256u, 0x1001u};
  if (filter_distill_sample(ok, d, st, 200u) == FilterDecision::KEEP) ++pass;
  if (filter_distill_sample(ok, d, st, 200u) == FilterDecision::DROP_DUPLICATE) ++pass;
  DistillSample bad_t{6u, 0u, 910u, 350u, 256u, 0x1002u};
  if (filter_distill_sample(bad_t, d, st, 200u) == FilterDecision::DROP_BAD_META) ++pass;
  DistillSample short_s{2u, 0u, 910u, 350u, 4u, 0x1003u};
  if (filter_distill_sample(short_s, d, st, 200u) == FilterDecision::DROP_BAD_META) ++pass;
  DistillSample fal{2u, 0x04u, 950u, 500u, 128u, 0x1004u};
  if (filter_distill_sample(fal, d, st, 200u) == FilterDecision::DROP_FALLACY) ++pass;
  DistillSample low_p{2u, 0u, 849u, 500u, 128u, 0x1005u};
  if (filter_distill_sample(low_p, d, st, 200u) == FilterDecision::DROP_LOW_PRAMANA) ++pass;
  DistillSample low_s{2u, 0u, 920u, 150u, 128u, 0x1006u};
  if (filter_distill_sample(low_s, d, st, 200u) == FilterDecision::DROP_LOW_SURPRISE) ++pass;
  DistillSample ok2{4u, 0u, 880u, 200u, 512u, 0x1007u};
  if (filter_distill_sample(ok2, d, st, 200u) == FilterDecision::KEEP) ++pass;
  if (st.seen == 8u && st.kept == 2u && st.drop_dup == 1u && st.drop_surprise == 1u) ++pass;
  if (st.keep_rate_pm() == 250u) ++pass;
  if (d.seen(0x1001u) && d.seen(0x1007u) && !d.seen(0x1005u)) ++pass;
  if (g02_self_check()) ++pass;
  std::printf("Phase 101 (GLUTTONY G02 Filter) tests: %d/12 passed\n", pass);
  return (pass == 12) ? 0 : 1;
}
