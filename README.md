# High-Efficiency DC-DC Buck Converter: From Mathematical Sizing to Software-in-the-Loop (SiL) Validation

This repository showcases a complete, production-grade engineering lifecycle workflow for a synchronous **DC-DC Buck Power Electronic Converter**. The project bridges the gap between pure mathematical theory, multi-domain physical simulation, classical control loop design, and modern Model-Based Design (MBD) validation frameworks.

The entire system was designed, simulated, and verified across a 5-stage engineering pipeline:
1. **Analytical Electrical Design & Component Sizing** 
2. **First-Principles Switched-State Simulation (Simulink)** 
3. **Closed-Loop Transfer Function Control via Guillemin-Truxal** 
4. **High-Fidelity Physical Modeling & Parasitic Verification (Simscape)** 
5. **Software-in-the-Loop (SiL) Embedded C Microcontroller Deployment** 

---

## 🛠️ System Architecture Breakdown

### 📈 Phase 1: Analytical Electrical Sizing & Component Selection
The core architecture consists of a high-efficiency switching stage utilizing a transistor $T1$ working exclusively in blocking or saturation modes , a freewheeling commutation diode $D1$ , and a low-pass $L1C1$ output filter designed to attenuate high-frequency current and voltage switching ripples.

Using formal steady-state circuit analysis, individual components were mathematically sized using exact boundary ripple requirements:
* **Duty Cycle ($\mu$):** Governed by the targeted transformation ratio $U_{out} = U_{in} \cdot \mu$.
* **Inductor Sizing ($L1$):** Evaluated over the transistor conduction state ($t_{ON}$) based on the maximum allowed peak-to-peak inductor current ripple ($\Delta I_L$):
  $$\Delta I_L = \frac{(U_{in} - U_{out}) \cdot \mu}{f_s \cdot L}$$ 
* **Capacitor Sizing ($C1$):** Calculated by integrating the charging triangle wave current across the half-period interval to satisfy the strict output voltage ripple limit ($\Delta U_{out}$):
  $$\Delta U_{out} = \frac{\Delta I_L}{8 \cdot f_s \cdot C}$$ 

Component selection was finalized by querying real electrical parameters from industrial electronic suppliers like Mouser or DigiKey to verify maximum current thresholds ($I_{Tmax}$) and average diode current capacities ($I_D$).

---

### 💻 Phase 2: First-Principles Switched-State Simulation
Instead of jumping directly to automated graphical tools, the system was modeled from foundational Kirchhoff laws. By treating the transistor states as ideal binary configurations  ($\mu = 1$ when conducting , $\mu = 0$ when blocked ), we formulated a unified, non-linear state-space differential equation network mapping continuous inductor currents and capacitor states:

$$\frac{dI_L}{dt} = \frac{U_{in} \cdot \mu - U_C}{L}$$ 

$$\frac{dU_C}{dt} = \frac{I_L - \frac{U_C}{R}}{C}$$ 

This mathematical engine was constructed completely within a barebone **MATLAB-Simulink** block environment. Open-loop transient sweeps validated the precision of our theoretical calculations against simulated current and voltage ripple performance graphs.

---

### 🎛️ Phase 3: Analytical Closed-Loop Control (Guillemin-Truxal)
To eliminate open-loop voltage output errors and suppress transient oscillation under varying load profiles, a continuous closed-loop control system was designed.

* **Plant Linearization:** The continuous switched-state architecture was converted into a canonical transfer function representation, $H_p$.
* **Synthesis Method:** The **Guillemin-Truxal method** was applied to find the exact controller transfer function $H_c$. Rather than guessing PID gains via trial-and-error, a target second-order closed-loop system behavior $H_o$ was defined to force a specific settling time ($t_r$) with zero overshoot ($\sigma = 0$):
  $$H_c = \frac{1}{H_p} \cdot \frac{H_o}{1 - H_o}$$ 
* **Physical Constraints:** Output saturation dynamics (constraining the duty cycle strictly between $0$ and $1$)  and discrete sampling periods via Zero-Order Hold (ZOH) blocks were integrated to reflect real physical control limitations.

---

### 🔌 Phase 4: High-Fidelity Physical Simscape Modeling
To validate the ideal mathematical assertions against true physical constraints, the ideal switched model was compared against an advanced component schematic using the **Simscape Electrical** toolbox.

This high-fidelity model incorporates non-ideal parameters extracted directly from part datasheets:
* **Diode Parasitics:** Fixed forward voltage drop ($V_f$) and non-zero internal conduction resistance.
* **Inductor Non-Idealities:** Internal copper losses modeled as discrete DC Series Resistance (DCR).
* **Capacitor Parasitics:** High-frequency switching constraints modeled via Equivalent Series Resistance (ESR).
* **Component Tolerances:** Worst-case scenario validation using minimum manufacturer component tolerance bounds.

---

### 📟 Phase 5: Software-in-the-Loop (SiL) Microcontroller Deployment
Transitioning from a Model-in-the-Loop (MiL) context to real production code execution , the continuous controller $H_c$ was mapped directly to the digital domain:

1. **Digital Discretization:** The s-domain equation was mapped into a discrete z-domain matrix utilizing the `c2d` algorithm matched perfectly to the converter's PWM sample frequency.
2. **Difference Equation Extraction:** The discrete equation was expanded into an algebraic recurrency algorithm manageable by an 8-bit processing architecture.
3. **Embedded C Architecture:** Implemented production C source code optimized for an **ATmega328P MCU**. The discrete algorithm executes natively inside a fixed-step Interrupt Service Routine (`ISR(TIMER0_OVF_vect)`) tied directly to a hardware timer to maintain strict execution determinism.

A Virtual MCU (vMCU) compilation wrapper using a local MinGW-w64 compiler toolchain was introduced to feed the output control signals directly back into the Simulink physical environment, creating a closed-loop Software-in-the-Loop (SiL) verification pipeline.

---

## 📊 Verification Metrics & Deliverables
The simulation framework tracks critical hardware performance indicators:

* **Ripple Analysis:** Direct comparison of analytical ripple equations against transient Simscape voltage and current waveforms.
* **Transient Profile:** Real-time quantification of closed-loop settling profiles, system stability thresholds, and overshoot margin controls.
* **Filtering Evaluation:** Sensitivity sweeps over software input filtering factors to balance high-frequency sensor noise attenuation against path delay lag.