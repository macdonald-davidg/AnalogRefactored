/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Messages to and from the computer over USB MIDI: SysEx frames put together and cut apart, a queue on the way out. What is in them is up to message().
 * The wire format is the original's, so their editor works too. */
enum { GET = 0x11, SET_ = 0x12, IN_MAX = 0x2100, PIECE = 185, QUEUE = 0x8000 };
static const uint8_t MARK[8] = { 0xf0, 0x21, 0x25, 0x7e, 'G', 'P', '-', '2' };

/* ---- out: messages wait in a ring and leave a frame at a time, as the computer takes them */
static uint8_t q_[QUEUE]; static uint32_t q_in, q_out; static int sent_;                     /* a message: kind, length (2), data */
static uint8_t at_(uint32_t i) { return q_[i % QUEUE]; }
void editor_push(void) {
    if (!v_usb_on()) { q_out = q_in; sent_ = 0; return; }
    while (q_in != q_out) {
        int all = at_(q_out + 1) | at_(q_out + 2) << 8, n = all - sent_ > PIECE ? PIECE : all - sent_, len = 14 + 2 * n, packets = (len + 2) / 3 * 4; if (v_usb_out(0, 0) < packets) return;
        uint8_t f[14 + 2 * PIECE + 2], p[4 * ((sizeof f + 2) / 3)], *w = p; memcpy(f, MARK, 8); f[8] = at_(q_out); f[9] = (uint8_t)(all & 127); f[10] = (uint8_t)(all >> 7); f[11] = (uint8_t)(sent_ & 127); f[12] = (uint8_t)(sent_ >> 7);
        for (int i = 0; i < n; i++) { uint8_t b = at_(q_out + 3 + (uint32_t)(sent_ + i)); f[13 + 2 * i] = b >> 4; f[14 + 2 * i] = b & 15; } f[len - 1] = 0xf7;
        for (int i = 0; i < len; i += 3) { int k = len - i > 3 ? 3 : len - i; *w++ = (uint8_t)(len - i > 3 ? 4 : 4 + k); for (int j = 0; j < 3; j++) *w++ = j < k ? f[i + j] : 0; }
        v_usb_out(p, packets); sent_ += n; if (sent_ >= all) { q_out += 3 + (uint32_t)all; sent_ = 0; }
    }
}
int editor_tell(const void *m, int n, int kind) {
    if (!v_usb_on()) return 0; if (n <= 0 || n + 3 > (int)(QUEUE - (q_in - q_out))) return -1; const uint8_t *p = m; q_[q_in % QUEUE] = (uint8_t)kind; q_[(q_in + 1) % QUEUE] = (uint8_t)n; q_[(q_in + 2) % QUEUE] = (uint8_t)(n >> 8);
    for (int i = 0; i < n; i++) q_[(q_in + 3 + (uint32_t)i) % QUEUE] = p[i]; q_in += 3 + (uint32_t)n; editor_push(); return 0;
}

/* ---- in ---- */
static int same(const uint8_t *a, const uint8_t *b, int n) { while (n--) if (*a++ != *b++) return 0; return 1; }
static uint8_t in_[IN_MAX + 64] __attribute__((aligned(4))); static int want_, got_;          /* the message being put together */
static int frame(const uint8_t *f, int n) {                                                  /* one SysEx, F0 to F7; the length of a message that is now complete, else 0 */
    if (n < 16 || !same(f, MARK, 8)) return 0; int all = f[9] | f[10] << 7, off = f[11] | f[12] << 7, k = (n - 14) / 2; if (!want_ || !off) { want_ = all; got_ = 0; } if (all != want_ || got_ + k > all || off + k > all || all > IN_MAX) { want_ = got_ = 0; return 0; }
    for (int i = 0; i < k; i++) in_[off + i] = (uint8_t)(f[13 + 2 * i] << 4 | (f[14 + 2 * i] & 15)); got_ += k; if (got_ < all) return 0; want_ = got_ = 0; memset(in_ + all, 0, 64); return all;
}
static void message(uint8_t *m, int n, int kind);
void editor_poll(void) {                                                                      /* from the main loop: at most one message at a time, so the screen goes on */
    static uint8_t b[512], s[512]; static int have, at, len; editor_push();
    for (;;) {
        if (at >= have) { at = 0; have = v_usb_in(b, sizeof b); if (have <= 0) { have = 0; return; } }
        while (at + 4 <= have) {
            const uint8_t *p = b + at; int cin = p[0] & 15; at += 4; static const uint8_t bytes[16] = { 0, 0, 2, 3, 3, 1, 2, 3, 3, 3, 3, 3, 2, 2, 3, 1 }; int n = bytes[cin]; if (!n) continue;
            int sys = cin == 4 || cin == 6 || cin == 7 || (cin == 5 && (p[1] == 0xf7 || !(p[1] & 0x80))) || (cin == 15 && p[1] < 0xf8);
            if (!sys) { uint8_t m[3] = { p[1], n > 1 ? p[2] : 0, n > 2 ? p[3] : 0 }; e_usb(m, n); continue; }
            for (int i = 1; i <= n; i++) { if (p[i] == 0xf0) len = 0; if (len < (int)sizeof s) s[len++] = p[i]; if (p[i] == 0xf7) { int k = s[0] == 0xf0 && s[len - 1] == 0xf7 ? frame(s, len) : 0; len = 0; if (k) { message(in_, k, s[8]); return; } } }
        }
        at = have;
    }
}
