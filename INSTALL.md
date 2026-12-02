# Install

There is no installable PS4 build yet. Do not copy the host audit files to a
console or deploy unrelated artifacts.

For host verification, install Git and Make, then run `make test` from the
repository root. To audit upstream source checkouts without building them, run
`m0/audit-sdk.sh /path/to/ps4-payload-sdk-source /path/to/OpenOrbis-source`.
The Git revisions and expected output are in [M0 results](m0/RESULTS.md).
