#include <cstdio>
#include "g05_gluttony_campaign_lock.hpp"
using namespace tr::gluttony;
int main() {
  int pass = 0;
  TeacherOutcome ok[5] = {
    {1u, 750u, 800u, 900u, 100u, 2ULL * GIB},
    {2u, 760u, 820u, 910u, 120u, 2ULL * GIB},
    {3u, 740u, 790u, 930u,  80u, 2ULL * GIB},
    {4u, 720u, 770u, 890u, 140u, 2ULL * GIB},
    {5u, 780u, 840u, 950u,  90u, 2ULL * GIB}
  };
  if (teacher_distill_passed(ok[0], 30u, 200u)) ++pass;
  auto low_g = ok[0]; low_g.post_student_pm = 760u;
  if (!teacher_distill_passed(low_g, 30u, 200u)) ++pass;
  auto hi_ewc = ok[0]; hi_ewc.ewc_drift_milli = 300u;
  if (!teacher_distill_passed(hi_ewc, 30u, 200u)) ++pass;
  auto low_p = ok[0]; low_p.pramana_pm = 800u;
  if (!teacher_distill_passed(low_p, 30u, 200u)) ++pass;
  auto over_sd = ok[0]; over_sd.shard_bytes = 3ULL * GIB + 1ULL;
  if (!teacher_distill_passed(over_sd, 30u, 200u)) ++pass;
  auto cert = make_gluttony_campaign_cert(ok, 30u, 200u);
  if (gluttony_campaign_cert_valid(cert) && cert.teachers_passed == 5u) ++pass;
  if (cert.avg_gain_pm == 54u && cert.total_sd_bytes == 10ULL * GIB) ++pass;
  auto bad_c = cert; bad_c.teachers_passed = 4u;
  if (!gluttony_campaign_cert_valid(bad_c)) ++pass;
  TeacherOutcome partial[5] = {ok[0], ok[1], ok[2], ok[3], low_g};
  auto pcert = make_gluttony_campaign_cert(partial, 30u, 200u);
  if (!gluttony_campaign_cert_valid(pcert) && pcert.teachers_passed == 4u) ++pass;
  if (g01_self_check() && g02_self_check() && g03_self_check() && g04_self_check()) ++pass;
  if (g05_self_check()) ++pass;
  if (gluttony_full_campaign_lock()) ++pass;
  std::printf("Phase 104 (GLUTTONY CAMPAIGN LOCK) tests: %d/12 passed\n", pass);
  return (pass == 12) ? 0 : 1;
}
