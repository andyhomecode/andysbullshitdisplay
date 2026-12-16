#include "feeds/feed.h"

//  _   _ ____    ____       _     _
// | | | / ___|  |  _ \  ___| |__ | |_
// | | | \___ \  | | | |/ _ \ '_ \| __|
// | |_| |___) | | |_| |  __/ |_) | |_
//  \___/|____/  |____/ \___|_.__/ \__|
//
// The national debt to the penny and its change since the update before, from
// the Treasury: free, no key, ~700 bytes, once per business day.
#define DEBT_URL        "https://api.fiscaldata.treasury.gov/services/api/fiscal_service/v2/accounting/od/debt_to_penny?sort=-record_date&page%5Bsize%5D=2&fields=record_date,tot_pub_debt_out_amt"
#define DEBT_REFETCH_MS 21600000  // 6h

static double g_debt = 0, g_debtChange = 0;  // dollars; 0 = unknown

static void fetchDebt() {
  JsonDocument doc;
  if (!fetchJson({"DEBT", DEBT_URL}, doc)) return;
  double now  = strtod(doc["data"][0]["tot_pub_debt_out_amt"] | "0", nullptr);  // strings
  double then = strtod(doc["data"][1]["tot_pub_debt_out_amt"] | "0", nullptr);
  if (now <= 0) return;
  g_debt       = now;
  g_debtChange = then > 0 ? now - then : 0;
  Serial.printf("DEBT: %.0f (%+.0f)\n", g_debt, g_debtChange);
}

// US DEBT, "$40.81T", "+$5.1B".
static bool showDebt(long) {
  if (g_debt <= 0) return false;
  showHeader(center8("US DEBT"));
  char buf[16];
  snprintf(buf, sizeof(buf), "$%.2fT", g_debt / 1e12);
  showFrame(center8(buf), 3000);
  if (g_debtChange != 0) {
    snprintf(buf, sizeof(buf), "%c$%.1fB", g_debtChange < 0 ? '-' : '+', fabs(g_debtChange) / 1e9);
    showFrame(center8(buf), 3000);
  }
  return true;
}

const Feed debtFeed = {"debt", showDebt, [] { return g_debt > 0; }, fetchDebt, DEBT_REFETCH_MS};
