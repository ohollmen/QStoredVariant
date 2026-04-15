#!/usr/bin/env python3
# Tiny test suite to test QStoredVariant CRUD modifications over the REST/HTTP (Using python requests)
import json
import os
import sys

import requests

otype = "users" # Object type in scope for this test
# Modification/Update, id number pairs for CRUD update op.
# Pass first elem in JSON Body, id in url: "/crud/{otype}/{uid}"

mods = [
  [{"byear": 1900}, 1],
  [{"byear": 1983}, 3],
  [{"fullname": "Jessica ZinPeng", "address": "Huirong St."}, 2],
]
# These are directly inser additions (no id): "/crud/{otype}"
adds = [
  {"fullname": "Harry Bolton", "address": "Bald Eagle Cliff", "byear": 0},
  {"fullname": "Betty MesserWagen ", "address": "Die Dritte Strasse", "byear": 1955},
]
# Delete "/crud/{otype}/{uid}"
dels = [
 #1,
 #2,
 #3
]
# For now sequence ops in order mods, adds, dels
# Create routine(s) to PUT, POST, DELETE, GET
# After each individual mods, adds, dels, Do a GET for modified entry (except for DELETE)

BASE_URL = os.environ.get("CRUD_BASE_URL", "http://127.0.0.1:8080")
if len(sys.argv) > 1:
  BASE_URL = sys.argv[1]

session = requests.Session()
session.headers.update({"Accept": "application/json"})


def assert_true(cond, msg):
  if not cond:
    raise AssertionError(msg)


def pretty(obj):
  return json.dumps(obj, indent=2, sort_keys=True)


def crud_url(*parts, trailing_slash=False):
  path = "/".join(str(p).strip("/") for p in parts if str(p) != "")
  url = f"{BASE_URL.rstrip('/')}/{path}"
  if trailing_slash and not url.endswith("/"):
    url += "/"
  return url


def expect_json_response(resp, expected_code=200):
  assert_true(resp.status_code == expected_code, f"Expected HTTP {expected_code}, got {resp.status_code}: {resp.text}")
  try:
    payload = resp.json()
  except requests.JSONDecodeError as exc:
    raise AssertionError(f"Response was not JSON: {resp.text}") from exc
  assert_true(payload.get("status") == "ok", f"Expected JSON status=ok, got: {pretty(payload)}")
  return payload


def get_list():
  resp = session.get(crud_url("crud", otype))
  payload = expect_json_response(resp, 200)
  data = payload.get("data")
  assert_true(isinstance(data, list), f"Expected list payload, got: {pretty(payload)}")
  # print(json.dumps(data));
  return data


def get_one(uid, expected_code=200):
  resp = session.get(crud_url("crud", otype, uid))
  if expected_code != 200:
    assert_true(resp.status_code == expected_code, f"Expected HTTP {expected_code}, got {resp.status_code}: {resp.text}")
    payload = resp.json()
    assert_true(payload.get("status") == "err", f"Expected JSON status=err, got: {pretty(payload)}")
    return payload
  payload = expect_json_response(resp, 200)
  data = payload.get("data")
  assert_true(isinstance(data, dict), f"Expected object payload, got: {pretty(payload)}")
  return data


def verify_fields(actual, expected):
  for key, value in expected.items():
    assert_true(actual.get(key) == value, f"Field mismatch for '{key}': expected {value!r}, got {actual.get(key)!r}")


def run_mod_tests():
  print(f"Running update tests against {BASE_URL}")
  for payload, uid in mods:
    resp = session.put(crud_url("crud", otype, uid), json=payload)
    body = expect_json_response(resp, 200)
    assert_true(body["data"].get("updated") is True, f"Update flag missing in: {pretty(body)}")
    row = get_one(uid)
    verify_fields(row, payload)
    print(f"PUT /crud/{otype}/{uid} ok")


def run_add_tests():
  print(f"Running insert tests against {BASE_URL}")
  for payload in adds:
    before = get_list()
    before_ids = {row["uid"] for row in before}

    resp = session.post(crud_url("crud", otype, trailing_slash=True), json=payload)
    body = expect_json_response(resp, 200)
    assert_true(body["data"].get("inserted") is True, f"Insert flag missing in: {pretty(body)}")

    after = get_list()
    after_ids = {row["uid"] for row in after}
    new_ids = sorted(after_ids - before_ids)
    assert_true(len(after) == len(before) + 1, "Insert did not increase row count by 1")
    assert_true(len(new_ids) == 1, f"Could not infer inserted row id from list delta: before={before_ids}, after={after_ids}")

    row = get_one(new_ids[0])
    verify_fields(row, payload)
    print(f"POST /crud/{otype}/ ok -> uid={new_ids[0]}")


def run_delete_tests():
  print(f"Running delete tests against {BASE_URL}")
  for uid in dels:
    resp = session.delete(crud_url("crud", otype, uid))
    assert_true(resp.status_code == 204, f"Expected HTTP 204, got {resp.status_code}: {resp.text}")
    get_one(uid, expected_code=404)
    print(f"DELETE /crud/{otype}/{uid} ok")


def main():
  initial_rows = get_list()
  print(f"Initial row count: {len(initial_rows)}")
  run_mod_tests()
  run_add_tests()
  run_delete_tests()
  print("All CRUD handler tests passed.")


if __name__ == "__main__":
  main()
