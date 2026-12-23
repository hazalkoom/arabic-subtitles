#!/usr/bin/env bash
# Run as a repository admin from a reviewed checkout. Requires gh and jq.
set -euo pipefail
cd "$(dirname "$0")/.."
repo="${1:?usage: tools/setup_github.sh OWNER/REPO}"
[[ "$repo" =~ ^[a-zA-Z0-9.-]+/[a-zA-Z0-9_.-]+$ ]] || exit 2
api="repos/$repo"
gh api "$api" | jq -e --arg repo "$repo" '.full_name == $repo and .permissions.admin and .default_branch == "main"'

apply_ruleset() {
  local file="$1" ids method=POST path="$api/rulesets"
  ids="$(gh api --paginate --slurp "$path?includes_parents=false&per_page=100" |
    jq -r --slurpfile want "$file" --arg repo "$repo" '.[][] |
      select(.source_type == "Repository" and .source == $repo and
        .name == $want[0].name and .target == $want[0].target) | .id')"
  if [[ -n "$ids" ]]; then
    [[ "$ids" =~ ^[0-9]+$ ]] || { echo "Ambiguous ruleset: $file" >&2; return 1; }
    path="$path/$ids"
    method=PUT
  fi
  local id
  id="$(gh api --method "$method" "$path" --input "$file" --jq .id)"
  gh api "$api/rulesets/$id" | jq -e --slurpfile want "$file" '
    .enforcement == "active" and .bypass_actors == [] and .conditions == $want[0].conditions and
    .target == $want[0].target and .name == $want[0].name and (.rules | contains($want[0].rules))'
}

for file in .github/rulesets/{main,tags}.json; do
  jq -e '.enforcement == "active" and (.rules | length > 0)' "$file" >/dev/null
done
gh api --method PATCH "$api" -F allow_rebase_merge=true -F allow_merge_commit=false \
  -F allow_squash_merge=false -F delete_branch_on_merge=true --silent
gh api "$api" | jq -e '.allow_rebase_merge and .delete_branch_on_merge and (.allow_merge_commit or .allow_squash_merge | not)'
apply_ruleset .github/rulesets/main.json
apply_ruleset .github/rulesets/tags.json
gh api --method PUT "$api/vulnerability-alerts" --silent
gh api --method PUT "$api/automated-security-fixes" --silent
gh api --method PUT "$api/private-vulnerability-reporting" --silent
gh api --method PATCH "$api" -f 'security_and_analysis[secret_scanning][status]=enabled' \
  -f 'security_and_analysis[secret_scanning_push_protection][status]=enabled' --silent
