# Final report: edit checklist (Group 19)

**Source text:** the live Google Doc "ME102B_Group19_Final_Report", as last saved on 2026-12-18 at 01:47 UTC.

**What's in this folder:**
- **`main.pdf`** is the file to submit. Every word is black.
- **`review.pdf`** is the same document with color marks:
  - **blue** = words Claude added;
  - **orange** = words Claude changed.

  Everything else is your own wording, copied word for word. A script compared every sentence of the live doc with the PDF text. The only differences are the items in sections A–C below.

**How to use this list:** tick each box once you accept, reword or delete the item. Items are numbered 1–59 so you can refer to them by number.

---

## A. Words and sentences added (blue in review.pdf)

- [ ] **1. Figure 1, second photo (new).** A crop of Figure C2 showing two stations with their canisters lifted off. Its callout labels are:
  - "③ pocket disc (rotates)"
  - "③ gear"
  - "③ gear pair"
  - "② gearmotor + encoder"
- [ ] **2. Figure 1 caption.** Added after your sentence:
  > Right: two stations with their canisters lifted off (crop of Figure C2), showing the moving parts ② and ③.
- [ ] **3. After "…the screen reads "EXTRA PIECE" and the motor stops."** Added:
  > Table 1 compares our P3 plan with the finished device.
- [ ] **4. Table 1 (new).** Caption: "Initial desired functionality (P3 design review) compared with the achieved specifications." The rubric asks for initial vs. achieved functionality, and the doc had no such table.

  | Function | Initial plan (P3) | Achieved |
  |---|---|---|
  | Pill types | 6 types on one rotary indexing plate | 3 canisters, each with its own tilted 60 mm pocket disc |
  | Singulation | Elastomeric wiper flaps and a normally closed gate | Pocket sized to the pill; the 50° tilt drops extra pieces back |
  | Drive | 15T:40T spur stage (2.67:1) | 1:1 pair of 14-tooth gears, ¼ in D-shaft on two bearings |
  | Dose check | Photoelectric beam and load cell | IR beam counts every piece; load cell read 50–67 % high, so it is not used |
  | Pickup | Load cell detects pickup and sends reminders | Select confirms pickup; 5 min screen reminder; optional phone alert |
  | Schedule & UI | 3 in LCD, knob and two buttons | 2.8 in TFT, knob and two buttons; 12 entries (weekdays, time, 1–6 pieces) on a DS3231 clock |
  | Faults | – | Stop on an extra piece, 750 ms without encoder progress or 60 s per piece |
  | Cost | $553.68 BOM subtotal | $375.15 partial subtotal (Appendix A) |

- [ ] **5. End of "Motor torque and speed – Static Analysis".** Added:
  > In our MuJoCo simulation of this gear drive (Appendix E), the motor torque peaked at 0.074 N·m during normal dispensing, below the 0.0993 N·m estimate.
- [ ] **6. End of "Position feedback".** The rubric asks for skills from earlier ME courses. Added:
  > These calculations use the statics, free-body diagrams and bending stress from ME C85, and the encoder, interrupt and event-checker code builds on ME 100 and the ME 102B labs.

  ⚠ **Please check the course numbers.** Change them to the courses you actually took.
- [ ] **7. Figure 4 (state diagram): two new states and four new arrows.** Your diagram did not show two states that the code does have. Added:
  - States **7 Bowl ready** and **8 Group handoff**.
  - Arrow from Calibration to 7: "Test dispense (panel or serial) / show "Check the bowl""
  - Arrow from 7 to 2: "Select (bowl checked) / turn wheel"
  - Arrow from 3 to 8: "Count reached, next canister due / stop motor"
  - Arrow from 8 to 2: "Stop confirmed / start next canister"
- [ ] **8. Figure 4 note.** Added at the end:
  > Canister 3 turns 75° where a label says 30°.
- [ ] **9. After "…An extra piece or 750 ms without encoder progress under drive stops the run."** Added:
  > In our simulated three-canister run (Appendix E), pieces moved through the funnel at 0.57 to 1.40 m/s, so a 2.8 mm thick tablet blocks the beam for at least 2.8/1.40 = 2.0 ms and a 21.75 mm capsule for at most 21.75/0.57 = 38 ms. Both fit the 1 to 350 ms window that the beam code accepts.
- [ ] **10. End of "Advice for future teams".** Added:
  > Simulating each disc design before printing it also worked well for us (Appendix E).
- [ ] **11. Appendix E, "Physics simulations made with Claude" (entirely new).** It has these sections:
  - "How a simulated trial works"
  - "Choosing the feed mechanism", with Table E1 (rotor, shuttle and inclined-disc concepts)
  - "Sizing the pockets for our pills", with Table E2 (pocket and canister stress tests)
  - "Funnel, beam and drive"
  - "Limits of the simulations"
  - Figure E1 (three replay screenshots)
  - Links to the simulation code and results at commit ab7dfd4

  Read it in review.pdf, where every word is blue. Its numbers come from `COMPARISON.md` and the results files on the `feature/v7-canister` branch.

## B. Words changed (orange in review.pdf)

- [ ] **12. "aris" → "arose"** ("…as issues with load cell failures and sensitivity problems arose…"). The live doc shows "aris" (an edit in progress); the earlier PDF had "arised".
- [ ] **13. Figure 4 note: "(line 592)" → "(line 645)".** `canStartScheduleFromScreen` sits at lines 645–649 of `Display_HUZZAH32.ino` in the code in Appendix D.
- [ ] **14. Figure 4 note: one sentence changed.**
  - Before: "4 Weighing (load cell), 7 Bowl ready and 8 Group handoff are never entered in the default single-canister build."
  - After: "4 Weighing (load cell) is never entered in this build."
  - Why: state 7 is entered after a Calibration test dispense, and state 8 between canisters of a group schedule. Only state 4 is unreachable, because `BEAM_DEMO_DEFAULT = true`.
- [ ] **15. Appendix B: "which can be seen in figure B2" → "which can be seen in Figure 2".** The 10.05 mm and 8.775 mm spacing is drawn in Figure 2 (the shaft free-body diagram). Figure B2 is the rear-view photo set.

## C. Formatting only (no words changed)

- [ ] **16. Page setup.** 11 pt Times, 0.5–0.55 in margins. The main body ends on page 3, with images. Appendices start on page 4.
- [ ] **17. Figure 1 layout.**
  - The photo and the drive close-up sit side by side; the ①–⑥ key sits below in two columns.
  - The circled numbers in the text ("front panel ⑥", "pill canister ①", "point ④") are drawn to match the photo.
- [ ] **18. Equations** are typeset as displayed math, using your numbers unchanged.
- [ ] **19. Figure 4** is redrawn as a vector diagram with your labels. Some labels break over different lines than in your image.
- [ ] **20. Smaller fixes.**
  - The Google Docs page-break heading "Appendix A. Bill of materials (continued)" is dropped, because the LaTeX table continues by itself.
  - "pitch.This" now has a space after the period.
- [ ] **21. Links and attachment.**
  - Figure, table and appendix references are clickable.
  - References [1]–[6] are hyperlinked.
  - The code index in Appendix D shows live page numbers.
  - The full firmware (both Arduino folders, `firmware.zip`) is attached inside main.pdf (paperclip icon in Acrobat).
- [ ] **22. Appendix code.** All 16 files are printed from the doc in monospace, with line numbers. Transport.h is the same in both folders, so it is printed once.

- [ ] **57. Cover page (new).** It is styled like the Fall 2025 example: title, the Berkeley seal and wordmark (taken from that example), names, Group 19, the date, and the university/department/course lines. It is set in the example's Computer Modern font. The rest of the report stays in Times so the body still fits in 3 pages. The page after the cover is numbered 1.
  - The example also lists the professor, GSIs and tutor. Those lines are left out because the Fall 2026 staff names aren't anywhere in the project files. Tell me the names and I'll add them.
  - The date reads "December 17, 2026" (the due date). Change it if you want the submission date.
- [ ] **58. Equations rewritten with math symbols.** The numbers are unchanged; symbols were put in front of them:
  - τ_disc = 2[μmgr + τ_feed+brg] (it was "Disc torque =")
  - τ_m = τ_disc/η
  - r = mN/2, with φ = 20°
  - F_t = τ_m/r, F_r = F_t tan φ, F = √(F_t² + F_r²)
  - σ = F_t/(bmY)
  - R_f = F(8.775/10.05), R_r = F + R_f
  - t = L/v (beam timing)

  Degree and × signs are set in math. The labels "Tangential/Radial/Resultant force:" are kept next to the symbols.
- [ ] **59. Figure and table captions** are now smaller sub-text with a plain "Figure N." label, like the example.

## D. Corrections we suggest you make (NOT changed in the PDF, because they change your wording)

Main body:

- [ ] **23. "Each canister can save/load 12 entries".** In the code, `MAX_DOSES = 12` is the total for the whole device, not per canister. Suggested: "The device can save/load 12 entries…"
- [ ] **24. "Both gear loads are below the 1,470 N dynamic rating…".** These are the bearing loads (8.8 N and 18.9 N). Suggested: "Both bearing loads…"
- [ ] **25. "We still need to measure starting torque with a full canister." and "We still need to check the printed teeth for wear."** Graders read these as unfinished work. Either measure it and give the number, or move both into the reflection as things you would do next.
- [ ] **26. Pololu limit wording.** "gearbox's instantaneous limit of 0.245 N·m" (2.5 kg·cm) may be Pololu's recommended *continuous* load limit. Check the wording on the #5229 page. pololu.com is blocked from this sandbox, so it could not be checked here.
- [ ] **27. Figure 1, joints.** The rubric asks for joints to be labeled. Key ③ says "a shaft constrained by two bearings", but no callout points at the bearing tube. If a photo shows it, add a callout such as "③ shaft bearings (revolute joint)". It is hidden in the current photos, so Claude did not guess where it is.
- [ ] **28. Figure 1, callout ④.** It points at the front of the base; the funnel itself is hidden. Consider moving the ④ marker onto the visible chute, or say "(hidden)" in the key.
- [ ] **29. Reflection length.** "Advice for future teams" is three sentences. One more sentence on what you would do differently would answer that rubric line more clearly (for example, the load cell or the starting torque).
- [ ] **30. Optional: shaft bending stress** to strengthen the calculations. M = 10.1 N × 8.775 mm = 88.6 N·mm; σ = 32M/(πd³) ≈ 3.5 MPa at d = 6.35 mm, far below steel yield.

Appendix B (live-doc wording):

- [ ] **31.** "between the great shaft and the 6.35mm shaft": "great" is probably "motor" (the 3 mm motor shaft). Also add a space: "6.35 mm".
- [ ] **32.** "Given that both the shaft gear and motor gear were 3-D printed using PETG, and additional 0.15 mm was added…" is not a full sentence.
  - Suggested: "Because both gears were 3-D printed in PETG, an additional 0.15 mm was added…".
  - The earlier PDF cited [3] here; the citation is gone.
- [ ] **33.** "…housed within an 18 mm tube, each bearing measures in at…" is a comma splice. Use a period: "…18 mm tube. Each bearing measures…"
- [ ] **34.** "The bearing centre are positioned" → "The bearing centres are positioned".
- [ ] **35.** "bearing space" → "bearing spacing".
- [ ] **36.** "catch against the diver" → "catch against the divider".
- [ ] **37.** "multiple smaller tables" → "multiple smaller tablets".
- [ ] **38.** "check both the widest point and the outline of a pill capsule should be checked against the slot edges" has the verb twice. Suggested: "check both the widest point and the outline of a capsule against the slot edges…"
- [ ] **39.** "20.4mm" → "20.4 mm".

Files and logistics:

- [ ] **40. Code version.** The code in Appendix D matches the live doc as of 12/18 01:47 UTC. If the Arduino IDE copy changed after that, replace the files in `code/Display_HUZZAH32` and `code/Motor_Feather_V2`, then recompile.
- [ ] **41. Doc comments.** The live doc's comments could not be read through the Drive connector. Check them yourselves before submitting.
- [ ] **42. Overleaf.** Upload `ME102B_Group19_final_report_overleaf.zip` as a new project.
  - Set the compiler to pdfLaTeX.
  - Set the main document to `main.tex`.
  - To make the color-marked copy, compile `review.tex` instead.

## E. BOM cross-check (Appendix A vs. the "BOM 102B" sheet and the reimbursement receipts)

Checked against:
- every tab of the "BOM 102B" Google Sheet (last edited 12/17);
- the uploaded `Reimbursements.xlsx` (19 receipts, $1,142.09).

The reimbursement totals add up correctly ($619.44 + $407.37 + $115.28 = $1,142.09). Problems with the reimbursement form itself are listed separately in `REIMBURSEMENT_NOTES.md`. That file was sent to you directly and is not in the repo, because it holds personal details.

- [ ] **43. Remove the asterisk from five prices that were really ordered.** The sheet lists a purchaser for each. The screen, HX711 and "charger" are named on October receipts. The clock and beam fit inside the 10/26 Adafruit receipt total, so confirm those two on the itemized receipt:
  - TFT $29.95
  - Clock $17.50
  - IR beam $2.95
  - Amplifier $11.50
  - DC adapter $30.00 (the sheet's "12V Battery Supply" row is the Mean Well GST90A12; it is the "charger" on the 10/26 DigiKey receipt)

  Then the cost sentence becomes: "Our order-based lines total **$354.25**. Estimated lines add **$20.90**, bringing the partial subtotal to $375.15." The total does not change.
- [ ] **44. "Unit prices in dollars come from our November orders."** Several prices came from the Oct 26–27 orders (TFT, clock, beam, HX711, load cell, DC adapter). Suggested: "…from our October and November orders."
- [ ] **45. Motor board does not match the sheet.**
  - BOM: Feather ESP32 V2, Adafruit #5400, $19.95*.
  - Sheet, 11/13 tab: two ESP32 Feather **HUZZAH32** (#3591) at $20.95.
  - The code is written for the Feather V2. Check the itemized 11/13 Adafruit receipt. If it shows #5400, use that price and remove the asterisk. If the motor board really is a HUZZAH32, fix this row, the Figure 3 label and Appendix C.
- [ ] **46. Regulator does not match the sheet.**
  - BOM, Figure 3 and Appendix C: LM2596 buck module, unpriced.
  - The sheet and the first Pololu order: a **Pololu #4085** 5 V regulator ($17.95).
  - Check which one is on the board, and make all three places agree. If it is the #4085, its price goes in the BOM.
- [ ] **47. Push buttons.**
  - BOM: "12 mm momentary, Panel CAD, –".
  - Purchases: 2× CW Industries buttons on DigiKey (Sheet1, $4.20); 4× Adafruit #1445 **16 mm** listed on the 11/17 tab; and an Amazon "buttons" receipt on 11/17.
  - Measure the installed buttons and fill in the size, source and price. This also settles the "12 mm button size … design references" sentence below the table.
- [ ] **48. Missing: M1.6 screws.** Since the Dec 7 motor-mount revision, each motor is held by 2 × M1.6 × 3 screws, and two packs were bought (Amazon, $6.60 each). Suggested row: `6 | Motor face screws | M1.6 × 3, two per motor | Amazon | $6.60 (pack)`.
- [ ] **49. Missing: M3 socket screws.** An Amazon M3 socket screw set was bought on 11/30 ($11.01). If the M3 × 10/12/16/30 screws in the fastener table came from it, add it as a priced line.
- [ ] **50. Possibly missing: encoder breakouts.** Six Pololu #4770 JST-SH breakouts were bought on 11/13 ($1.49 each). If three are on the board, add them.
- [ ] **51. Panel knob.** The BOM has $0.95* (Adafruit #562); the sheet has $3.00 from a search link. $0.95 is the #562 list price. Keep it, or use the receipt price.
- [ ] **52. TB6612: no change needed.** The $6.95 matches the DigiKey order (2 × Adafruit #2448 at $6.95, 11/28–30). The 11/13 Adafruit order also bought four at $5.95 direct. This closes the "$5.95 vs $6.95" question raised earlier.
- [ ] **53. Bought but not in the final build.** It is fine to leave these out of the BOM:
  - shaft collars (9414T6 × 12);
  - shims (99040A505, 0.005 in; the build uses a printed 0.6 mm washer);
  - 3 mm to ¼ in couplers (the sheet says ServoCity, but the receipt is Amazon);
  - the 10/27 prototype shaft, collar and bearing order;
  - the spare motors and load cells;
  - the LiPo battery 4-pack on the 11/13 tab (no receipt was found for it).

  Optionally, add one sentence saying spares and prototype parts are excluded.
- [ ] **54. Filament.** Four Bambu PLA rolls were bought ($62.83). The BOM says the subtotal excludes filament. Since most of the device is printed, consider adding it as one line.
- [ ] **55. Total spent vs. BOM.** Receipts total $1,142.09, against $375.15 in the BOM subtotal and $553.68 in P3. If you want Table 1's Cost row to mention money actually spent, that is the number to use. Optional.
- [ ] **56. Updated subtotal if you take items 43 and 48–50.** $375.15 + $6.60 (M1.6 pack) + $11.01 (M3 set) + $4.47 (three #4770 breakouts) = **$397.23**. Add the button and regulator prices from items 46–47 once you know them.
