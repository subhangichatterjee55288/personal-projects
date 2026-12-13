# NexTest — User Story Cards

Generated: 2026-08-05  
Total Stories: 7  
Total Story Points: 10  

---
### US-0001 — `processIncomingFrame`
**ASIL:** unknown  **Points:** 2  
**Story:** As a automotive software engineer, I want to invoke processIncomingFrame() with valid and invalid inputs, so that I can confirm correct behaviour under all specified conditions.  

**Acceptance Criteria:**
- AC1: processIncomingFrame() returns expected result for all valid equivalence classes
- AC2: processIncomingFrame() handles boundary values (min, max, min±1, max±1) without crash
- AC3: processIncomingFrame() returns defined error code (not undefined behaviour) for invalid inputs

---
### US-0002 — `getEngineRpm`
**ASIL:** unknown  **Points:** 1  
**Story:** As a automotive software engineer, I want to invoke getEngineRpm() with valid and invalid inputs, so that I can confirm correct behaviour under all specified conditions.  

**Acceptance Criteria:**
- AC1: getEngineRpm() returns expected result for all valid equivalence classes
- AC2: getEngineRpm() handles boundary values (min, max, min±1, max±1) without crash
- AC3: getEngineRpm() returns defined error code (not undefined behaviour) for invalid inputs

---
### US-0003 — `getVehicleSpeedKph`
**ASIL:** unknown  **Points:** 1  
**Story:** As a automotive software engineer, I want to invoke getVehicleSpeedKph() with valid and invalid inputs, so that I can confirm correct behaviour under all specified conditions.  

**Acceptance Criteria:**
- AC1: getVehicleSpeedKph() returns expected result for all valid equivalence classes
- AC2: getVehicleSpeedKph() handles boundary values (min, max, min±1, max±1) without crash
- AC3: getVehicleSpeedKph() returns defined error code (not undefined behaviour) for invalid inputs

---
### US-0004 — `getFaultStatus`
**ASIL:** D  **Points:** 2  
**Story:** As a safety engineer, I want to invoke getFaultStatus() with valid and invalid inputs, so that I can ensure ASIL-D functional safety requirements are met.  

**Acceptance Criteria:**
- AC1: getFaultStatus() returns expected result for all valid equivalence classes
- AC2: getFaultStatus() handles boundary values (min, max, min±1, max±1) without crash
- AC3: getFaultStatus() returns defined error code (not undefined behaviour) for invalid inputs
- AC4: getFaultStatus() traced to safety requirement with ASIL-D rationale
- AC5: getFaultStatus() achieves required branch coverage per ISO 26262-6 Table 12

---
### US-0005 — `parseEngineStatus`
**ASIL:** B  **Points:** 1  
**Story:** As a protocol parser, I want to invoke parseEngineStatus() with valid and invalid inputs, so that I can validate correct protocol message interpretation.  

**Acceptance Criteria:**
- AC1: parseEngineStatus() returns expected result for all valid equivalence classes
- AC2: parseEngineStatus() handles boundary values (min, max, min±1, max±1) without crash
- AC3: parseEngineStatus() returns defined error code (not undefined behaviour) for invalid inputs
- AC4: parseEngineStatus() traced to safety requirement with ASIL-B rationale
- AC5: parseEngineStatus() achieves required branch coverage per ISO 26262-6 Table 12
- AC7: parseEngineStatus() rejects malformed DoIP header (wrong magic, payload overflow)

---
### US-0006 — `parseWheelSpeeds`
**ASIL:** B  **Points:** 2  
**Story:** As a protocol parser, I want to invoke parseWheelSpeeds() with valid and invalid inputs, so that I can validate correct protocol message interpretation.  

**Acceptance Criteria:**
- AC1: parseWheelSpeeds() returns expected result for all valid equivalence classes
- AC2: parseWheelSpeeds() handles boundary values (min, max, min±1, max±1) without crash
- AC3: parseWheelSpeeds() returns defined error code (not undefined behaviour) for invalid inputs
- AC4: parseWheelSpeeds() traced to safety requirement with ASIL-B rationale
- AC5: parseWheelSpeeds() achieves required branch coverage per ISO 26262-6 Table 12
- AC7: parseWheelSpeeds() rejects malformed DoIP header (wrong magic, payload overflow)

---
### US-0007 — `main`
**ASIL:** unknown  **Points:** 1  
**Story:** As a automotive software engineer, I want to invoke main() with valid and invalid inputs, so that I can confirm correct behaviour under all specified conditions.  

**Acceptance Criteria:**
- AC1: main() returns expected result for all valid equivalence classes
- AC2: main() handles boundary values (min, max, min±1, max±1) without crash
- AC3: main() returns defined error code (not undefined behaviour) for invalid inputs

