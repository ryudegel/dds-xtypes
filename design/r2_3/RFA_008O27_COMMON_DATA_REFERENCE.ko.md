# RFA-008o27 — common data reference (PARTIAL)

Parent `f044195168b08a9296d2bce77b79114260702b49`. DCR-517 PENDING. Source only; [skip ci].

- `BindingDataReference::read_typed_values` previously inspected the same owner/lease twice. Reuse the first valid view for the existing collection selector and subsequent native lookup in the synchronous call. The selector still validates the same member/self ID and charges identical logical work. The non-template callers retain the existing selector entry point; no new public API or data ownership.
- `clone` with nil owner returns Precondition, matching invalid owner/expired loan and NativeData::clone; output remains unchanged. The existing fixture covers nil clone, expired alias and typed output preservation. No tests executed.
- No change to the one NativeData/LoanLease authority, includes, canonical contracts, CDR core or public signatures. Reduced duplicate inspection is a source-level change, not a measured performance claim.
- Remaining: loan-source complex copy materializes a detached native sample before destination copy; eliminating it needs an audited borrowing boundary and rollback/lifetime proof. Complete function/caller audit, exact accounting, actual allocator peak, ABI and independent review remain OPEN. 008o27 PARTIAL; 008o28~o32 OPEN, 009b HOLD, WP13/14 G1~G7 OPEN.
