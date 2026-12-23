## Cold-eyes loop log

| Loop | Date | Lanes | Q1 | Q2 | Q3 | Q4 | Outcome |
|------|------|-------|----|----|----|----|---------|
| impl | 2026-10-30 | none | - | - | - | - | Not a review: no reviewer was dispatched (this project cancels the gate). Implementation recorded in the spec: two refusal rules testparm and Samba's link handling showed were needed, whyRefused as an Item virtual, heldFolders, the review page's sentence, and Leap 16.0's wsdd settled. |
| GRND-0111 | 2026-10-30 | none | - | - | - | - | Not a review: no reviewer was dispatched (this project cancels the gate). § 4.7 amended: changing the list brings no update once Samba and wsdd are found. |
| GRND-0114 | 2026-11-04 | none | - | - | - | - | Not a review: no reviewer was dispatched (this project cancels the gate). GRND-0073's VM recipe found a share on a fresh ext4 drive listed but not opened, its unlabelled root blocking smbd. § 4.6 gains step 4, labelling each parent; INV-14 and recipe step 9 added. |
| GRND-0118 | 2026-11-20 | none | - | - | - | - | Not a review: no reviewer was dispatched (this project cancels the gate). The 2026-11-07 reinstall found restorecon failing on a missing parent, so Samba was never enabled. § 4.6 step 4 labels only parents that exist and the check names a missing shared folder; INV-14 and § 6 amended. |
| GRND-0136 | 2026-12-23 | none | - | - | - | - | Not a review: no reviewer was dispatched (this project cancels the gate). The 2026-12-22 review found an unreadable smb.conf let each run add the include line again and take over an owner's share. § 4.6's check reads CouldNotTell for an smb.conf that exists and cannot be read, and plans nothing; INV-7 amended, its test list gains anUnreadableSmbConfPlansNothing. |
