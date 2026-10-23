// External
import { describe, expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS } from "@smoothie-control/contracts";
import { decode_manifest } from "../index.ts";
import { encode } from "./runtime_helpers.ts";

const record = (index: number) => `  - {path: "screens/s${index}.yaml", byte_length: 1, sha256: "${"0".repeat(64)}", media_type: "application/vnd.smoothie-control.screen+yaml"}\n`;
const manifest_of = (count: number) => encode(`schema_version: "0.1"\npackage_id: p\npackage_version: "1"\nentry_screen: "screens/s0.yaml"\nfiles:\n${Array.from({ length: count }, (_, index) => record(index)).join("")}`);

describe("package manifest size (serialized-fields-v0.1: bounded by the package budget, not the per-document limits)", () => {
 it("should decode a manifest of 60,000 files, far past max_document_bytes and max_sequence_items", () => {
  const bytes = manifest_of(60_000);
  expect(bytes.byteLength).toBeGreaterThan(DEFAULT_LIMITS.max_document_bytes);
  const result = decode_manifest(bytes, DEFAULT_LIMITS);
  expect(result.ok && result.value.files.length).toBe(60_000);
 }, 30_000);
 it("should reject a manifest listing more files than max_package_files", () => {
  const result = decode_manifest(manifest_of(11), { ...DEFAULT_LIMITS, max_package_files: 10 });
  expect(!result.ok && result.error.code).toBe("limit_exceeded");
 });
 it("should reject a manifest larger than max_package_bytes", () => {
  const bytes = manifest_of(100);
  const result = decode_manifest(bytes, { ...DEFAULT_LIMITS, max_document_bytes: 1024, max_package_bytes: bytes.byteLength - 1 });
  expect(!result.ok && result.error.code).toBe("limit_exceeded");
 });
});
