// ChirpStack v4: Device profile -> Codec -> JavaScript functions
function decodeUplink(input) {
  var b = input.bytes;
  if (input.fPort !== 2 || b.length !== 16 || b[0] !== 1) {
    return { errors: ["unknown payload"] };
  }
  function i32(o) { return b[o] | (b[o + 1] << 8) | (b[o + 2] << 16) | (b[o + 3] << 24); }
  var f = b[1];
  var pos = !!(f & 0x01), spd = !!(f & 0x02);
  return { data: {
    seq: b[2], satellites: b[3],
    latitude: pos ? i32(4) / 1e7 : null,
    longitude: pos ? i32(8) / 1e7 : null,
    heading_deg: pos ? b[14] * 2 : null,   // курс на движение; ненадежден при ниска скорост
    speed_kmh: spd ? Math.round((b[12] | (b[13] << 8)) * 0.36) / 10 : null,
    peak_g: b[15] / 10,
    position_valid: pos, speed_valid: spd,
    overspeed: !!(f & 0x04), impact: !!(f & 0x08), fall: !!(f & 0x10),
    imu_fault: !!(f & 0x20), gnss_fault: !!(f & 0x40)
  } };
}

// Downlink обект: {"command":"collision","alert_id":5,"ttl_s":8}
//              или {"command":"set_limit","limit_kmh":50}
// Опашката трябва да е с FPort 10.
// Кодерът се изпълнява при изпращане от опашката: ако backend подаде issued_unix,
// възрастта се мери от създаването на тревогата (препоръчително).
function encodeDownlink(input) {
  var d = input.data;
  var codes = { cancel: 0, collision: 1, avalanche: 2, weather: 3, slow_down: 4, set_limit: 16 };
  var c = codes[d.command];
  if (c === undefined) return { errors: ["unknown command"] };
  if (c === 16) {
    var cms = Math.round(d.limit_kmh / 0.036);
    if (!(cms >= 278 && cms <= 4167)) return { errors: ["limit out of range"] };
    return { fPort: 10, bytes: [1, c, cms & 255, cms >> 8, 0, 0] };
  }
  var unix = d.issued_unix !== undefined ? d.issued_unix : Math.floor(Date.now() / 1000);
  // GPS time = unix - 315964800 + 18 leap seconds
  var tow16 = ((Math.floor(unix) - 315964800 + 18) % 604800) & 0xffff;
  var ttl = d.ttl_s === undefined ? 10 : d.ttl_s;
  if (!(ttl >= 1 && ttl <= 255)) return { errors: ["ttl out of range"] };
  return { fPort: 10, bytes: [1, c, d.alert_id & 255, ttl, tow16 & 255, tow16 >> 8] };
}
