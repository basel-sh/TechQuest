# RAB presentation rehearsal

Seven slides. Seven minutes of presentation, followed by three minutes for jury Q&A and the selected stress test. Transition lines fit inside the existing timings.

## Confirmed roles

- Member 1: Basel Shrief, leader, Firmware and FSM.
- Member 2: Ali Mahmoud Ahmed, Hardware and faults. Ali also owns and presents the entire mobile application.
- Member 3: Reem Khalid, IoT and local HMI.

## Speaking schedule

| Slide | Time | Presenter | Content |
| --- | --- | --- | --- |
| 1 | 00:00–00:45 | Basel | Opening, roles, threat model |
| 2 | 00:45–02:15 | Basel | Firmware, FSM, scheduling and NVS |
| 3 | 02:15–03:30 | Ali | Connections, power and fault supervision |
| 4 | 03:30–04:30 | Ali | Selected component rationale |
| 5 | 04:30–05:30 | Basel | Rejected alternatives and trade-offs |
| 6 | 05:30–05:50 | Reem | IoT and local HMI |
| 6 | 05:50–06:15 | Ali | Entire mobile application explanation |
| 7 | 06:15–07:00 | Basel, Ali handles app | Real demonstration and jury invitation |

Planned narration: Basel 4:00, Ali 2:40, Reem 0:20. Any mobile explanation during the real demo belongs to Ali and must fit within slide 7’s 45 seconds.

## Transition lines

### Basel continues from opening to firmware

“I’ll begin with the state machine that controls every access decision.”

### Basel to Ali, slide 2 to 3

Basel: “Those firmware rules depend on reliable hardware. Ali will show how the connections, power and fault handling support them.”

Ali: “Thanks, Basel. Here is how each signal reaches the controller, and how a detected fault commands the latch to lock.”

### Ali continues from hardware to component selection

“Each connection follows from the component’s job. Here is why we selected these parts.”

### Ali to Basel, slide 4 to 5

Ali: “Those are the parts we selected. Basel will explain the control and electrical conflicts that ruled out the alternatives.”

Basel: “We rejected each alternative for a specific engineering reason.”

### Basel to Reem, slide 5 to 6

Basel: “With the hardware and control decisions covered, Reem will explain how users see the safe’s status.”

### Reem’s complete short section

“The safe makes its decisions locally. Our IoT link publishes its status through HiveMQ. The local display guides the user, and the buttons keep PIN entry on the safe. If Wi-Fi drops, local control continues. Ali will now show the mobile application he built.”

At build 3, after the JSON appears, advance for the automatic Reem-to-Ali handoff. Reem does not explain the phone or app.

### Ali’s mobile section

“I built the mobile companion to give this status a dedicated phone view. It shows the safe state, failed attempts, light reading, commanded latch position and recovery information. Access decisions stay on the ESP32.”

Point to the phone and explain the extra deliverable. The deck’s phone is explicitly an illustration unless a real screenshot has been added. Use the actual application for the demonstration.

### Ali to Basel, slide 6 to 7

Ali: “Basel, let’s show the complete sequence on the real system.”

Basel: “Let’s demonstrate the complete sequence on the real system.”

Basel narrates the local PIN, light action and latch behavior. Ali operates and explains the mobile application. Basel does not take an app explanation.

### Final jury invitation

Basel: “That completes our demonstration. We are ready for your questions and your chosen stress test.”

During jury questions, Basel answers Firmware/FSM, Ali Hardware/faults/mobile, and Reem IoT/local HMI.

## Delivery

The outgoing speaker looks toward the incoming speaker on the last sentence. The animated handoff plays automatically without an extra slide or click. One person advances the deck. Prepare hardware, laptop, Wi-Fi and actual phone before the slot. Rehearse using the actual prototype and only describe observed test outcomes.
