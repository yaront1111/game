# PROJECT SENTINAL — Product Requirements Document

> Working title. This project is an original spiritual successor to systemic city-defense strategy games. Do not use X-COM names, characters, factions, art, audio, UI, lore, or other protected content in the shipped product.

| Field | Value |
|---|---|
| Document | Product Requirements Document (PRD) |
| Version | 0.1.0 |
| Status | Approved for prototype implementation |
| Date | 2026-06-20 |
| Engine | Unreal Engine 5.8.x, pinned per branch |
| Primary platform | Windows PC, keyboard and mouse |
| Product type | Premium single-player strategy/simulation game |
| Development approach | C++-first authoritative simulation; Blueprint/content-driven presentation |
| AI tooling | Unreal MCP for editor assistance; no runtime LLM dependency in the prototype |

## 0. How to use this document

This PRD is the source of truth for product intent and prototype scope. It is written so a human team or an AI coding agent can begin implementation without inventing the core architecture.

The words **MUST**, **MUST NOT**, **SHOULD**, and **MAY** are normative:

- **MUST / MUST NOT**: required for acceptance.
- **SHOULD / SHOULD NOT**: default unless an Architecture Decision Record (ADR) explains a better choice.
- **MAY**: optional.

When implementation conflicts with this PRD, the agent must stop changing the affected design, record the conflict in an ADR proposal, and continue only on unaffected work. The PRD must never be silently rewritten to match accidental implementation.

---

# 1. Executive summary

**Project Sentinal** is a real-time city-defense strategy and simulation game about commanding a government-backed, semi-independent organization during an alien infiltration crisis.

The primary battlefield is not a detached combat map. It is a small, beautiful, persistent city whose buildings, factions, traffic, resources, politics, public services, and stories are connected by cause and effect.

Weapons, ammunition, medicine, industrial components, construction material, vehicles, alien artifacts, and other important resources do not teleport between inventory screens. They are produced, contained, loaded, transported, delayed, stolen, damaged, inspected, delivered, consumed, repaired, or destroyed. Every meaningful object has a continuous location, owner, container, and history, even when it is not rendered as a full Unreal Actor.

The player must defend the city while preserving the political mandate and economic systems that make defense possible. Stopping an alien craft may save hundreds of lives, but a crash into a factory can halt production, injure workers, block roads, raise prices, overload hospitals, trigger compensation claims, and turn factions against the player. Evidence, witnesses, media narratives, faction interests, and legal authority determine how responsibility is understood.

The first deliverable is not combat. It is a **Living Cargo Proof of Concept** proving that a resource can be produced, reserved, packed, loaded onto a real vehicle, routed across a real city graph, delayed by damage, delivered, consumed by production, reflected in prices and faction reactions, and preserved through save/load without duplication or teleportation.

---

# 2. Product vision

## 2.1 Elevator pitch

Command a city-defense organization in a living retro-future metropolis under alien infiltration. Track real shipments, investigate compromised factions, negotiate political authority, and make dangerous interventions whose physical, economic, and political consequences continue long after the explosions stop.

## 2.2 Player fantasy

The player should feel like the director of a powerful but constrained emergency organization:

- Able to see the whole city, but never fully know the truth.
- Able to deploy force, but accountable for collateral damage.
- Able to influence factions, but unable to directly control them.
- Able to interrupt supply chains, but forced to live with shortages.
- Able to uncover conspiracies through evidence rather than arbitrary meters.
- Able to watch individual trucks, crates, weapons, buildings, and people connect into citywide stories.

## 2.3 Emotional target

The game should repeatedly create the feeling:

> “I solved the immediate crisis, but the city remembers exactly how I solved it.”

## 2.4 Unique product promise

The defining promise is **physical and causal continuity**:

1. Important resources have persistent identity or persistent batch identity.
2. Transfers require valid source, destination, container, capacity, and route.
3. Important cargo moves through the city rather than changing inventory instantly.
4. Damage changes actual capacity and access, not only cosmetic state.
5. Political reactions emerge from ownership, casualties, evidence, dependency, ideology, and prior history.
6. The UI can explain why a shortage, opinion change, delay, or incident occurred.

---

# 3. Product goals

## G1 — Make the city the main character

The city MUST feel like a connected organism rather than a decorative mission selector. A building’s function, owner, occupants, inventory, access, utilities, and political importance must matter.

## G2 — Make logistics visible and actionable

The player MUST be able to inspect important goods from origin to destination, observe the vehicle carrying them, and intervene in their route or protection.

## G3 — Turn collateral damage into systemic consequence

Damage MUST affect production, transport, services, faction behavior, public opinion, legal claims, reconstruction, and story opportunities according to context.

## G4 — Create autonomous factions with understandable motives

Factions MUST buy, sell, cooperate, compete, conceal information, react to threats, and pursue goals without waiting for player input. Their decisions must be explainable in debug tools.

## G5 — Make alien infiltration a hidden social and economic threat

Aliens MUST be able to compromise people, buildings, and organizations; influence policy; redirect resources; fabricate narratives; and create chaos before open warfare dominates.

## G6 — Remain a strategy game, not an accounting application

Economic depth MUST produce decisions, vulnerability, and stories. Detail that does not change player choices SHOULD be aggregated.

## G7 — Build a technically scalable simulation

The game MUST simulate many persistent records without requiring one UObject or Actor per item, citizen, or distant vehicle.

## G8 — Support safe AI-assisted development

Unreal MCP MAY accelerate editor work, tests, asset inspection, data creation, and repetitive setup, but generated changes MUST remain reviewable, deterministic, source-controlled, and independent of the AI at runtime.

---

# 4. Non-goals

The following are explicitly outside the initial product or prototype scope:

- A traditional freeform city builder where the player zones every street and building.
- A full national election simulator.
- A fully closed economic model accounting for every household purchase.
- One persistent physics Actor for every stored item.
- Brick-by-brick destruction of every structure.
- A first-person or third-person action mode.
- Multiplayer, replication, live service, or competitive balance.
- Runtime dependency on a hosted generative AI service.
- Procedurally generated dialogue that can rewrite game rules.
- A city of millions of individually simulated citizens.
- Final tactical combat during the first proof of concept.
- Automatic engine or plugin upgrades by an AI agent.

---

# 5. Design pillars

## 5.1 Everything important is somewhere

A weapon is in a machine output slot, rack, crate, truck, warehouse, agent inventory, evidence locker, or world location. A shipment is not merely “in transit”; it has a carrier and route progress. A casualty occupies a location and may require transport to a hospital.

## 5.2 Consequences propagate through systems

Events create chains rather than isolated modifiers. The systems should support consequences such as:

`Bridge damage → route loss → delivery delay → production pause → equipment shortage → police weakness → crime increase → political pressure`

## 5.3 The truth and the believed truth are different

The simulation stores ground truth. Factions and the player possess observations, evidence, rumors, and beliefs. Political response is based on believed responsibility, not omniscient truth.

## 5.4 Autonomy creates stories

Factions must act for their own survival and interests. The player influences a moving city rather than solving static puzzles.

## 5.5 Readability over invisible complexity

Every major simulation effect must have a player-facing explanation. The UI must answer “what happened?”, “why?”, “who knows?”, “what will happen next?”, and “what can I do?”

## 5.6 Detail earns its cost

A system deserves detail when it creates at least one of the following:

- A meaningful decision.
- A vulnerability or opportunity.
- A visible city behavior.
- A political consequence.
- A memorable story.
- A useful investigation trail.

Otherwise it should be represented as a batch, capacity, service, or statistic.

## 5.7 Beautiful miniature, dangerous machine

The city should be visually attractive and readable from an isometric strategy camera, then reveal traffic, workers, loading operations, damage, and emergency response as the camera approaches street level.

## 5.8 Consequence is felt, not just recorded

The persistent simulation is a means, not the product. A consequence that is only *recorded* in state — accurately and traceably — has not yet done its job; it must become a player-facing *moment* the player would tell a story about. Where a system carries a consequence the player caused or must react to, the design MUST specify how that consequence is *surfaced and felt*, not only how it is computed. Accurate data that never lands emotionally is the failure mode this project most needs to avoid. See ADR-0012; normative obligations live in §9.4, §14.6, §20.6, §23.4, §25.7, §25.8, and §26.5.

---

# 6. Target audience and experience

## 6.1 Audience

Primary audience:

- Players of systemic strategy, management, simulation, and squad tactics games.
- Players who enjoy emergent stories, inspectable systems, and consequences.
- Players comfortable with pausing, overlays, tooltips, and multi-step planning.

## 6.2 Session structure

- Typical session: 45–120 minutes.
- Campaign target: 25–50 hours for the first complete release, subject to content production.
- Save-anywhere outside irreversible transition sequences.
- Pause and tactical pause are core accessibility and strategy features.

## 6.3 Difficulty philosophy

Difficulty should affect pressure, uncertainty, opponent competence, and recovery time—not hide essential information or inflate enemy health without explanation.

## 6.4 Accessibility baseline

The product MUST plan for:

- Full pause.
- Adjustable simulation speed.
- Scalable UI and text.
- Rebindable keyboard/mouse controls.
- Subtitles and text logs for spoken information.
- Color-independent status indicators.
- Reduced camera shake and flash options.
- Confirmation for destructive strategic orders.

---

# 7. Setting and tone

## 7.1 Setting

A compact, vertical, retro-future city governed by a coalition of public agencies, corporations, unions, security organizations, civic groups, criminal networks, and media institutions.

The city initially appears clean, prosperous, and optimistic. Alien infiltration exploits its dependencies and tensions. As the crisis progresses, the same city can become fortified, damaged, propagandized, rationed, divided, or partially occupied.

## 7.2 Visual direction

Default direction:

- Clean corporate retro-futurism with strong color and readable silhouettes.
- Dense vertical architecture and layered transport routes.
- Optimistic public spaces contrasted with industrial logistics and hidden decay.
- Faction identity expressed through architecture, signage, vehicles, uniforms, and lighting.
- Damage and repair remain visible over time.
- Isometric strategic readability with optional close street-level inspection.
- No playable first-person mode in the planned first release.

## 7.3 Tone

Serious systemic consequences with moments of dark humor, civic absurdity, propaganda, bureaucratic conflict, and human resilience. The game should not become relentlessly grim.

---

# 8. Player role and authority

The player commands **Sentinal**, a government-chartered but operationally independent city-defense organization.

## 8.1 Initial authority

The organization begins with:

- A legal charter.
- Limited government funding.
- One headquarters/base.
- A small vehicle and agent roster.
- Emergency response authority within defined rules.
- Access to selected intelligence and city infrastructure.
- Political oversight by a city council or senate-equivalent body.

## 8.2 Player freedoms

The player may develop toward lawful, diplomatic, militarized, commercially dependent, covert, or authoritarian methods. The game should react rather than force a single moral route.

## 8.3 Constraints

The player is constrained by:

- Funding and payroll.
- Public mandate.
- Legal authorization.
- Faction cooperation.
- Supply availability.
- Transport time.
- Evidence quality.
- Personnel and vehicle readiness.
- Infrastructure damage.
- Alien misinformation and infiltration.

## 8.4 Failure conditions

Possible campaign failures include:

- Alien control reaches an irreversible threshold.
- The city’s critical systems collapse.
- Sentinal loses its charter and operational capability.
- Headquarters and continuity assets are destroyed without recovery.
- The government formally surrenders or becomes controlled.

Failure should usually be preceded by recoverable decline, not a surprise game-over meter.

---

# 9. Core gameplay loops

## 9.1 Moment-to-moment city loop

1. Observe traffic, incidents, alerts, deliveries, and faction activity.
2. Inspect a building, shipment, vehicle, person, faction, or incident.
3. Identify a threat, shortage, opportunity, or suspicious pattern.
4. Issue an order: investigate, dispatch, escort, reroute, purchase, negotiate, compensate, restrict, seize, repair, or prepare.
5. Advance time while watching physical execution.
6. React to changes, delays, evidence, and unintended consequences.

## 9.2 Daily strategic loop

1. Review threat and city health.
2. Allocate budget and personnel.
3. Secure critical supply chains.
4. Manage faction relationships and government oversight.
5. Investigate infiltration.
6. Respond to crises.
7. Repair damage and restore services.
8. Advance research and organizational capability.
9. Interpret news, evidence, and faction behavior.

## 9.3 Campaign loop

1. Detect unusual events.
2. Discover alien methods and compromised networks.
3. Build capability and alliances.
4. Survive escalation from covert infiltration to open conflict.
5. Expose or neutralize collaborator factions and alien cells.
6. Preserve enough of the city to sustain resistance.
7. Resolve the invasion through campaign-specific endgame operations.

## 9.4 Time controls

Required controls:

- Pause.
- Normal speed.
- Multiple acceleration levels.
- Auto-pause rules configurable by alert category.
- Tactical pause during future combat.

Time controls MUST NOT trivialize active threats: pausing or slowing time buys deliberation, not safety. During an active crisis or combat, the escalation clock (§23.4) advances on simulation time, so deliberation costs ground (ADR-0012).

The simulation must remain deterministic for a fixed seed and command sequence regardless of render frame rate.

---

# 10. World scope

## 10.1 Full-game target

Provisional target for the first complete city:

- 4–6 distinct districts.
- 80–150 strategically meaningful buildings.
- 10–14 major factions plus the player and alien forces.
- 1,000–3,000 persistent vehicle records, with only a subset visually represented.
- 100–400 visible traffic entities depending on camera and performance tier.
- Tens of thousands of persistent item or cargo-lot records.
- Hundreds of named important people; broader population represented by households, workplaces, and cohorts.
- Ground roads, elevated routes, loading areas, and selected air routes.

These are capacity targets, not a promise to fill the city before the vertical slice proves the design.

## 10.2 Prototype target

The first proof of concept uses:

- One small district.
- 10–12 placeholder buildings.
- The player plus three NPC factions.
- Two persistent cargo trucks.
- A small number of purposeful ambient vehicles.
- One production chain.
- One bridge or critical road edge.
- One scripted or simulated disruption.
- One political/economic consequence chain.

---

# 11. City model

## 11.1 City graph

The city is represented by interconnected graphs and registries:

- **Road graph**: lanes, intersections, capacity, direction, restrictions, damage, congestion, and travel cost.
- **Air graph**: later phase; lanes/corridors, landing points, hazards, restrictions.
- **Utility graphs**: power, water, and data capacity in later milestones.
- **Building access graph**: loading bays, public entrances, secure entrances, parking, roof pads.
- **Faction/economic graph**: ownership, contracts, dependency, debt, and trade.

## 11.2 Districts

A district has:

- Identity and visual language.
- Population/household cohorts.
- Land-use mix.
- Public order and confidence.
- Service coverage.
- Traffic demand.
- Faction influence.
- Local prices and shortages where relevant.
- Alien activity and suspicion.

## 11.3 Buildings

Every strategically meaningful building MUST have persistent simulation state even when its world Actor is unloaded.

Required building fields:

- Stable building ID.
- Definition ID and display name.
- World transform / plot reference.
- Legal owner faction.
- Occupant/tenant factions.
- Building function tags.
- Staff, resident, and visitor capacity.
- Inventory containers.
- Production/service modules.
- Loading and access points.
- Structural modules and condition.
- Utility demand and availability.
- Security and surveillance capability.
- Political importance.
- Insurance and repair status.
- Alien infiltration and known suspicion state.
- Current incidents and restrictions.

## 11.4 Building modules

Buildings are composed of functional modules, not individual bricks:

- Structure/frame.
- Floor or zone sections.
- Loading bay.
- Public entrance.
- Secure entrance.
- Storage.
- Production machinery.
- Power connection.
- Water connection.
- Communications.
- Security/surveillance.
- Fire suppression.
- Medical/service capacity.
- Landing pad where applicable.

Module state:

`Intact → Degraded → Disabled → Destroyed → UnderRepair → Intact`

Damage to a module must change relevant capability. Cosmetic destruction alone is insufficient for critical modules.

## 11.5 Interiors

- The prototype does not require playable interiors.
- Important buildings may expose loading bays, lobbies, roof pads, and inspection rooms.
- Future tactical interiors may be modular or separate streamed/instanced spaces while preserving the parent building’s persistent state.
- Not every building requires a unique handcrafted interior.

---

# 12. Physical object and resource model

## 12.1 User-facing rule

> Every important resource has a continuous location, owner, container, and route. It may change visual representation, but it may not silently teleport.

## 12.2 Resource classes

### A. Unique persistent objects

Individually tracked:

- Weapons.
- Vehicles.
- Alien artifacts.
- Specialized equipment.
- Evidence objects.
- Named prototypes.
- Important machinery.

Typical fields:

- Persistent entity ID.
- Definition ID.
- Serial number.
- Manufacturer and production batch.
- Legal owner and physical possessor.
- Location reference.
- Condition and maintenance state.
- Loaded contents or attachments.
- Provenance/event history references.
- Evidence status.

### B. Stackable cargo lots

Tracked by lot/batch and quantity:

- Ammunition.
- Components.
- Food.
- Medicine.
- Fuel/energy cells.
- Construction material.
- Industrial raw material.
- Consumer goods.
- Waste and hazardous material.

A lot may split or merge only through audited transactions. Lot lineage must remain inspectable.

### C. Continuous network utilities

Represented as network flow/capacity rather than millions of objects:

- Electricity.
- Water.
- Data/communications.
- District heating or other setting-specific utilities.

### D. Service capacities

Represented as available capacity with responsible providers:

- Labor-hours.
- Hospital beds.
- Police response capacity.
- Repair crews.
- Freight handling slots.
- Research capacity.

Service capacity is not a physical item, but its providers, facilities, staff, and transport dependencies are physical/persistent.

## 12.3 Representation tiers

A persistent object may use one of four runtime representations:

| Tier | Representation | Use |
|---|---|---|
| 0 | Simulation record only | Stored, distant, or irrelevant to current view |
| 1 | Mass/instanced lightweight entity | Visible ambient traffic or crowds |
| 2 | Lightweight Actor | Important vehicle/object needing interaction but not full physics |
| 3 | Full Actor | Nearby, selected, opened, dropped, damaged, or in combat |

Transitioning tiers MUST preserve entity ID, transform/route progress, contents, condition, and ownership. Representation is never authoritative over the simulation record.

## 12.4 Containers

Valid containers include:

- Building inventory zones.
- Storage racks.
- Crates and pallets.
- Vehicle cargo holds.
- Character inventory/equipment slots.
- Evidence lockers.
- Production input/output buffers.
- World pickup locations.

Each container has:

- Capacity by mass, volume, slots, and allowed tags as needed.
- Owner/manager.
- Access/security rules.
- Location.
- Child contents.
- Reservation state.

## 12.5 Location invariant

Every unique object or lot MUST have exactly one authoritative location at any time:

- In a container.
- Equipped/carried by an entity.
- At a world transform.
- In production/consumption with an explicit transaction.
- Destroyed/consumed with a terminal event.

An item may not exist in two inventories. An item may not have no location unless it is terminally destroyed/consumed.

## 12.6 Transfer transaction

All movement between containers uses a transaction service with states:

`Requested → Validated → Reserved → Handling → InTransit → Delivered → Committed`

Failure/cancellation states:

`Rejected, Cancelled, Interrupted, Lost, Seized, Destroyed, RolledBack`

A transfer MUST be atomic at the inventory level and MUST create ledger events. Direct inventory array mutation outside this service is forbidden.

## 12.7 Visible cargo rule

A truck carrying 200 rifles does not need 200 actively simulated physics meshes. It MUST have a real manifest containing the individual rifle records. Visually it may show sealed rifle crates. Opening, unloading, inspecting, stealing, or destroying the cargo may promote selected contents to higher representation tiers.

---

# 13. Production and economy

## 13.1 Economic design objective

The economy exists to create strategic dependencies, shortages, leverage, recovery choices, and stories. It is not intended to reproduce every private transaction.

## 13.2 Economic actors

- Government treasury.
- Sentinal budget/accounts.
- Faction accounts.
- Building businesses/services.
- Logistics providers.
- Off-map import/export gateways.

## 13.3 Production recipe

A production recipe may require:

- Input item lots.
- Labor/service capacity.
- Power and other utilities.
- Functional machinery modules.
- Time.
- License/technology.
- Security or cleanliness conditions.

It produces:

- Unique items and/or cargo lots.
- Waste/by-products.
- Events and accounting entries.

## 13.4 Production job states

`Planned → WaitingInputs → WaitingCapacity → Running → Paused → Completed`

Terminal exceptions:

`Cancelled, Failed, Destroyed, Seized`

A job must expose why it is blocked.

## 13.5 Orders and contracts

A demand creates an order. A supplier may accept it and generate one or more production and shipment jobs. Required order fields:

- Buyer and seller.
- Resource definition/quantity.
- Price and payment terms.
- Origin and destination.
- Deadline and priority.
- Carrier or shipping method.
- Risk/insurance terms.
- Legal status.

The prototype may simplify negotiation but MUST retain the entities and state transitions.

## 13.6 Pricing

Prices are based on understandable components rather than random variation:

- Base price.
- Local stock cover/scarcity.
- Production cost.
- Transport distance and congestion.
- Route risk.
- Urgency.
- Faction relationship.
- Policy/tax/embargo.
- Black-market premium.

The UI must show a price breakdown. Initial pricing may use a bounded multiplier rather than a full exchange order book.

## 13.7 Money continuity

Payments MUST create paired accounting entries. The prototype does not require full double-entry accounting UI, but value must not appear or disappear without a source/sink event such as government allocation, off-map trade, wages, destruction, fines, or maintenance.

## 13.8 Recovery and deadlock prevention

The city includes controlled off-map imports and emergency government stockpiles so one destroyed chain does not permanently deadlock the campaign. Imports are slower, more expensive, politically constrained, and vulnerable at entry points.

## 13.9 Prototype production chain

Initial chain:

`Industrial Components lot + labor capacity + power → Rifle item instances → rifle crate → cargo truck → Sentinal armory or police warehouse`

The prototype MUST show blocked production when components fail to arrive.

---

# 14. Logistics

## 14.1 Shipment

A shipment is a persistent entity connecting one or more transfer orders to a carrier mission.

Required fields:

- Shipment ID.
- Contract/order references.
- Origin and destination.
- Cargo manifest.
- Carrier faction.
- Assigned vehicle and driver/crew where applicable.
- Route plan and route version.
- Current route edge/progress.
- Priority, deadline, risk, and insurance.
- Status and failure reason.
- Escort assignment.

## 14.2 Shipment lifecycle

`Created → AwaitingCargo → Loading → Ready → Departed → EnRoute → Arrived → Unloading → Complete`

Possible branches:

`Delayed, Rerouting, HeldAtCheckpoint, Attacked, Damaged, Stolen, Seized, Abandoned, Destroyed`

## 14.3 Handling

Loading and unloading take time and require:

- Functional access/loading module.
- Available handling capacity.
- Vehicle proximity.
- Security permission.
- Container compatibility.

The player should be able to see important loading operations at close zoom.

## 14.4 Route risk

Route cost includes:

- Travel time.
- Congestion.
- Damage/blockage.
- Checkpoints/restrictions.
- Faction territory.
- Known threat.
- Vehicle capability.
- Cargo legality.

## 14.5 Interception

Important shipments may be:

- Escorted.
- Inspected.
- Diverted.
- Stolen.
- Seized legally or illegally.
- Sabotaged.
- Destroyed.

The result must operate on actual vehicle and cargo state.

## 14.6 Loss is felt

A lost, stolen, seized, or destroyed important shipment MUST surface as a player-facing beat, not a silent status change: a **loss dossier** identifying the named shipment and cargo, the believed responsible party (on known evidence, per §18), and the downstream effect. Where attribution supports it, an interception MUST also register a **two-currency consequence** per §5.8 — a material loss (cargo/funding) and a social one (a standing grievance or reprisal hook against the believed interceptor). This generalizes the POC disruption chain (§35.7) and AC-10 from a scripted scenario to a standing rule (ADR-0012).

---

# 15. Traffic simulation

## 15.1 Purpose-driven traffic

Every visible vehicle SHOULD have a purpose. Important economic and emergency vehicles MUST have a persistent mission. Ambient civilian traffic may be generated from demand cohorts, but every visible trip must have an origin, destination, route, and reason.

Trip purposes include:

- Freight delivery.
- Worker commute.
- Police response.
- Ambulance transport.
- Repair/construction response.
- Faction personnel movement.
- Sentinal deployment.
- Smuggling.
- Evacuation.
- Media response.

## 15.2 Simulation levels

- **Strategic traffic**: persistent route-edge progress for all important vehicles.
- **Lightweight visible traffic**: Mass/ZoneGraph or equivalent representation near the camera.
- **Hero vehicle traffic**: Actor/Chaos representation when selected, colliding, damaged, or in combat.

## 15.3 Road behavior

Traffic responds to:

- Lane direction and speed.
- Intersection control.
- Capacity and congestion.
- Wrecks and road damage.
- Emergency priority.
- Checkpoints.
- Protests/riots.
- District restrictions.
- Time-of-day demand.
- Weather later if it creates gameplay value.

## 15.4 Rerouting

When an edge becomes blocked or too costly:

1. The route version becomes invalid.
2. The vehicle finishes a safe local maneuver or stops.
3. The route planner requests a new valid route.
4. ETA and shipment status update.
5. Relevant parties receive an event/notification.

## 15.5 No cosmetic-only freight

A freight truck may not be spawned solely as decoration if the UI identifies it as carrying goods. Its manifest and destination must be real.

---

# 16. Factions

## 16.1 Faction categories

The full game should support a mix of:

- City government and agencies.
- Police/security/military organizations.
- Manufacturers.
- Logistics and infrastructure providers.
- Labor unions and civic organizations.
- Medical/scientific institutions.
- Media organizations.
- Criminal networks.
- Ideological or religious groups.
- Alien collaborators and infiltrated organizations.

## 16.2 Faction state

Required fields:

- Stable faction ID and definition.
- Leadership/personality profile.
- Ideology and policy preferences.
- Accounts and budget.
- Buildings, vehicles, personnel, and inventory.
- Contracts and dependencies.
- Current goals and threat assessment.
- Known information and beliefs.
- Internal stability.
- Infiltration state.
- Relationship vectors toward other factions.

## 16.3 Multi-axis relationships

Relationships are not one reputation number. Track at least:

- **Trust**: belief that the actor keeps agreements and tells the truth.
- **Respect**: perceived competence and legitimacy.
- **Fear**: expectation of harmful capability.
- **Dependency**: inability to function without the actor’s goods/services/protection.
- **Ideological alignment**: compatibility of values/policies.
- **Grievance**: accumulated unresolved harm.
- **Public pressure**: external pressure on the faction to support or oppose.

A derived stance may summarize these for UI, but underlying axes drive behavior.

## 16.4 Autonomous action

Factions may:

- Place and accept orders.
- Route shipments.
- Protect assets.
- Repair property.
- Negotiate and form agreements.
- Refuse access or trade.
- Conduct propaganda.
- Investigate incidents.
- Bribe, threaten, or lobby.
- Sabotage rivals.
- Smuggle restricted goods.
- Cooperate with or resist aliens.
- Request Sentinal aid.

## 16.5 Explainable macro-AI

Faction decisions use authored goals, utility scoring, budgets, cooldowns, and known information. Debug output must list:

- Considered actions.
- Utility components.
- Disqualifying constraints.
- Selected action.
- Expected outcome.

A runtime generative model must not control authoritative faction decisions.

---

# 17. Politics and legal authority

## 17.1 Scope

Politics should produce authorization, funding, restrictions, investigations, and alliances without becoming a full election simulation in the initial release.

## 17.2 Political systems

- Government funding votes or scheduled reviews.
- Emergency powers.
- Rules of engagement.
- Property access warrants.
- Compensation claims.
- Public inquiries.
- Embargoes and trade permissions.
- Faction lobbying.
- Media/public pressure.
- District confidence.

## 17.3 Player mandate

The player’s mandate is affected by:

- Threats prevented.
- Civilians protected.
- Property and service damage.
- Evidence of necessity.
- Compliance with authorization.
- Faction testimony.
- Propaganda and media narratives.
- Compensation and reconstruction response.
- Repeated patterns of behavior.

## 17.4 Political decisions

The player may spend political capital to:

- Request emergency budget.
- Close roads or districts.
- Search a property.
- Seize cargo.
- Compel a faction to share data.
- Suspend normal procurement.
- Authorize higher-risk weapons.
- Negotiate immunity or cooperation.

---

# 18. Truth, evidence, and belief

## 18.1 Ground truth

The simulation records what actually happened:

- Actors involved.
- Commands and weapons used.
- Damage source.
- Cargo and casualties.
- Time and location.
- Authorization state.
- Causal links.

Ground truth is not automatically available to the player or factions.

## 18.2 Evidence

Evidence may include:

- Camera recordings.
- Witness statements.
- Weapon fragments and serial numbers.
- Vehicle telemetry.
- Communications intercepts.
- Medical or biological samples.
- Cargo records.
- Financial transactions.
- Building access logs.
- Fabricated or altered evidence.

Evidence fields:

- Subject/claim.
- Source.
- Reliability.
- Authenticity status.
- Chain of custody.
- Accessibility/owner.
- Which factions know it.
- Whether it is public.

## 18.3 Beliefs

Each faction may maintain beliefs about:

- Who caused an incident.
- Whether aliens exist or are responsible.
- Whether the player is competent, honest, or dangerous.
- Whether another faction is infiltrated.
- Expected future shortages or attacks.

Beliefs update from evidence, trust in the source, ideology, propaganda, and self-interest.

## 18.4 Incident attribution

An incident has both:

- **True attribution**: authoritative causal record.
- **Perceived attribution**: belief distribution by faction/public.

Political consequences use perceived attribution, modified by direct interests and legal rules.

---

# 19. Alien infiltration

## 19.1 Purpose

Infiltration makes the city dangerous before open combat and turns economic, political, and information systems into part of the invasion.

## 19.2 Infiltration targets

- Named people.
- Faction leadership.
- Building staff and security.
- Supply chains.
- Media channels.
- Government offices.
- Police/military units.
- Logistics firms.

## 19.3 Infiltration stages

Provisional stages:

1. **Exposure** — contact, contamination, recruitment, or observation.
2. **Foothold** — hidden agents/resources establish access.
3. **Influence** — decisions, shipments, or information begin changing.
4. **Control** — key people or systems act for alien goals.
5. **Conversion/Occupation** — overt transformation or takeover.

## 19.4 Willing collaboration vs compromise

A faction may support aliens because it is:

- Secretly controlled.
- Ideologically aligned.
- Blackmailed.
- Economically dependent.
- Misled about the threat.
- Deliberately opportunistic.

These causes should produce different evidence and remedies.

## 19.5 Infiltration actions

- Redirect or contaminate cargo.
- Hide biological material.
- Block investigations.
- Fabricate evidence.
- Create shortages or unrest.
- Fund collaborators.
- Sabotage defenses.
- Encourage excessive player responses.
- Prepare open attacks.

## 19.6 Detection

Detection arises from anomalies and evidence, not a single omniscient scanner. Examples:

- Missing cargo.
- Unusual route changes.
- Access-log contradictions.
- Biological traces.
- Financial transfers.
- Leadership behavior changes.
- Repeated protection of suspicious sites.

---

# 20. Incidents, destruction, and reconstruction

## 20.1 Incident record

Every significant event creates or updates an incident containing:

- Incident ID and type.
- Time window and location.
- Involved entities/factions.
- Causal event references.
- Casualties and property loss.
- Goods lost/damaged/seized.
- Service interruption.
- Authorization context.
- Evidence.
- True and perceived attribution.
- Claims, investigations, and resolutions.

## 20.2 Damage model

Damage operates at functional module level. A visual Chaos event may represent breakage, but the authoritative result is a module state transition and associated losses.

Damage types may include:

- Structural.
- Fire/heat.
- Blast.
- Electrical.
- Chemical/biological.
- Alien corruption.
- Cyber/data disruption.

## 20.3 Collateral evaluation

Consequences consider:

- Necessity and prevented harm.
- Legal authorization.
- Available alternatives.
- Civilian casualties.
- Owner and tenant losses.
- Critical service impact.
- Evidence quality.
- Prior warnings and player pattern.
- Compensation/recovery action.

## 20.4 Reconstruction

Repairs require:

- Assessment.
- Funding/insurance decision.
- Construction materials.
- Repair crew/service capacity.
- Physical delivery and access.
- Time.

Repair vehicles and materials are real logistical entities. Repaired modules restore capability. Scarred visuals may remain.

## 20.5 Debris and cleanup

Debris may block lanes, reduce building access, create salvage, and require cleanup. Physics simulation should settle into an optimized persistent state rather than leave unlimited active rigid bodies.

## 20.6 Collateral is felt

Collateral damage is a primary source of the regret/restraint feeling and MUST be both *anticipable* and *consequential*:

- **Before** a player action with collateral risk, the UI MUST offer a collateral-risk preview naming the at-risk parties (faction-owned or critical-service buildings, civilian exposure) so restraint is a real decision, not a post-hoc surprise.
- **After** a collateral incident, the consequence MUST surface as a two-currency beat per §5.8 — funding/legal exposure **and** faction standing/mandate — attribution-gated on evidence (§18, §20.3), linked to the persistent visual scar (§20.4).

This promotes §35.7 step 9 and AC-10 to a standing mechanic (ADR-0012).

---

# 21. Citizens and important people

## 21.1 Hybrid population model

Most citizens are represented through:

- Household cohorts.
- Workplaces.
- Commute demand.
- District needs and opinions.
- Casualty/evacuation exposure.

Important people are individual persistent entities:

- Faction leaders.
- Sentinal agents and scientists.
- Suspects.
- Witnesses.
- Key workers.
- Political officials.
- Named story characters.

## 21.2 Citizen consequences

Citizens may:

- Lose work when buildings close.
- Require evacuation or treatment.
- Change district confidence.
- Protest or cooperate.
- Become witnesses or recruits.
- Relocate between districts.
- Be affected by shortages and propaganda.

The prototype only needs occupancy counts and casualties/service demand, not full individual schedules.

---

# 22. Story director

## 22.1 Purpose

The Story Director converts simulation state into paced, authored story opportunities without violating the simulation.

## 22.2 Storylet model

A storylet contains:

- Preconditions.
- Required/forbidden world states.
- Eligible participants and locations.
- Setup commands issued through normal services.
- Escalation stages.
- Resolutions and consequences.
- Cooldowns and pressure cost.

## 22.3 Rules

- The Story Director MUST NOT directly teleport resources or overwrite faction beliefs.
- It MUST request actions through the same command/transaction APIs used by gameplay.
- It may select valid factions, buildings, shipments, and people based on current state.
- It must avoid repeatedly targeting the same weak link unless narratively justified.
- It must maintain a pressure budget to create recovery periods.

## 22.4 Runtime text

Initial news, reports, and dialogue use authored templates with variable insertion. Runtime LLM text generation is deferred and cannot be an authoritative dependency.

---

# 23. Combat direction

Combat is planned after the city simulation proves itself.

## 23.1 Combat form

- Fully real-time RTS-style control.
- Tactical pause and order queue.
- Squad/agent selection.
- Cover, line of sight, suppression, destructible functional modules, and civilian risk.
- Weapons and ammunition use the same persistent item system as the city layer.

## 23.2 Integration rule

Combat outcomes must write back to the city simulation:

- Ammunition consumed.
- Weapons damaged/lost.
- Casualties.
- Evidence recovered.
- Building modules damaged.
- Cargo seized.
- Witnesses created.
- Faction and political consequences.

## 23.3 Prototype exclusion

The Living Cargo POC does not implement tactical combat. It may trigger a scripted interdiction/damage incident through a test command to validate downstream systems.

## 23.4 Tension and escalation

Combat and active crises MUST produce a dread→triumph arc rather than a flat optimization exercise — the failure mode where deliberate, paused play is *less* engaging than naive play. A **pause-safe escalation clock** advances on the fixed-step simulation clock (§9.4, §27.7) while a crisis is active: alien spread, reinforcement timers, hostage/casualty timers, or objective decay MUST keep advancing so that tactical pause and slow speeds buy planning at a cost in ground, never a free freeze. The escalation clock is a derived, deterministic representation of authoritative state — it introduces no new authority (ADR-0012).

---

# 24. Player organization systems

Planned organization systems:

- Headquarters/base facilities.
- Personnel and teams.
- Vehicle fleet.
- Armory and evidence storage.
- Procurement and contracts.
- Funding and operating costs.
- Research/analysis.
- Legal authority and political mandate.
- Investigation cases.

Only budget, base inventory, procurement, and basic authority are required for the first vertical slice.

---

# 25. User experience and interface

## 25.1 Primary screens

1. **City View** — map, traffic, buildings, incidents, overlays, time controls.
2. **Entity Inspector** — building, vehicle, item, person, shipment.
3. **Faction View** — relationships, dependencies, beliefs, agreements, known assets.
4. **Incident & Evidence View** — timeline, damage, claims, evidence, attribution.
5. **Economy/Logistics View** — orders, production, inventory, shipments, bottlenecks.
6. **Organization View** — budget, personnel, fleet, base, research.
7. **News/Briefing View** — public narrative and strategic reports.

## 25.2 City View requirements

- Free pan, rotate, and zoom from strategic to close inspection.
- Select buildings and vehicles.
- Pause and speed controls always visible.
- Search by entity name/ID/type.
- Filterable event feed.
- Shipment route visualization.
- Road status and congestion overlay.
- Ownership/faction overlay.
- Supply/shortage overlay.
- Damage/service overlay.
- Infiltration/suspicion overlay based only on known intelligence.
- City tension/threat indicator reflecting current alert state (§26.5).

## 25.3 Inspector requirements

Every major inspector should expose:

- Current status.
- Owner/possessor.
- Location.
- Contents or dependencies.
- Active orders/jobs.
- Recent history.
- Problems and reasons.
- Relevant actions.

For an item, the player can inspect provenance. For a price, the player can inspect its factors. For a relationship change, the player can inspect contributing incidents.

## 25.4 Causality UI

The UI MUST provide a “Why?” path for major changes. Example:

`Rifle price +34%`

- Component stock cover below 1 day: +20%.
- Bridge closure increased freight cost: +8%.
- Supplier distrust surcharge: +6%.

Each factor can link to the relevant building, shipment, incident, or faction.

## 25.5 Notifications

Notifications have severity, category, source, expiry, and suggested actions. The player can configure auto-pause for:

- Hostile attack.
- Shipment attacked/lost.
- Critical production stopped.
- Major building/service disabled.
- New evidence.
- Political hearing/deadline.
- Alien exposure.

## 25.6 Debug UI

Development builds include toggles for:

- Ground truth vs known information.
- Entity IDs.
- Route graph and edge costs.
- Vehicle representation tiers.
- Container contents.
- Transfer state.
- Faction utility decisions.
- Event correlation chains.
- Simulation performance.
- Determinism hash.

## 25.7 Felt-consequence framing

The causality UI (§25.4) and notifications (§25.5) MUST do more than explain — their lead line for a major change MUST land the stake. For a significant consequence, the top-level presentation MUST name the human and player stake (who or what is harmed, and the player's own causal contribution where applicable) with severity-graded tone, before the inspectable factor breakdown. A relationship or price change the player caused is framed as a consequence, not only a number (per §5.8, ADR-0012). The detailed, traceable factor list (§25.3, §25.4) remains available beneath the framed line.

## 25.8 Objective and mandate compass

The UI MUST provide a persistent, always-available surface answering "what is at stake right now, what is my mandate, and what is a reasonable next action" — sufficient for a new player to understand, track, and influence the current systemic crisis **without developer explanation** (milestone M2 exit criterion). It draws only on known intelligence (§18) and never reveals ground truth. This is the project's primary onboarding surface (ADR-0012).

---

# 26. Art, presentation, and audio requirements

## 26.1 Art pillars

- Beautiful at strategic distance.
- Legible faction and function identity.
- Dense without visual noise.
- Visible logistics: loading bays, cargo, service vehicles, queues.
- Persistent consequence: damage, barricades, repairs, memorials, propaganda.
- Scalable detail through Nanite/HLOD/instancing where appropriate.

## 26.2 City construction

- Authoritative buildings are hand-placed or generated once with stable IDs.
- PCG may dress lots, sidewalks, props, vegetation, and non-authoritative detail.
- Regenerating PCG must not change gameplay entity identity or inventories.
- World Partition and Data Layers may organize/stream visual Actors; simulation records remain loaded independently.

## 26.3 Lighting

- Dynamic day/night and emergency lighting MUST respond to the city tension level (§26.5): palette, contrast, and emergency lighting shift toward unease as threat rises, including during apparent calm.
- Rendering choices must meet performance budgets before final quality settings are locked.
- Experimental UE features must remain replaceable behind content/technical adapters.

## 26.4 Audio

Audio should communicate function and crisis:

- Layered city ambience by district and time.
- Ambient bed and musical tension MUST shift with the city tension level (§26.5) so dread is audible under the bright surface, especially during apparent calm.
- Traffic and industrial activity.
- Sirens and emergency response.
- Faction media/announcements.
- Building-specific machinery.
- UI alert hierarchy.

The prototype requires only functional placeholder audio cues.

## 26.5 Threat-driven tension presentation

The city's bright, optimistic retro-future look (§7.2) is a deliberate aesthetic — and a risk: a cheerful, well-lit surface can drain tension (the single most-cited failure of the reference work). To carry dread *under* that surface, a normative city-wide **tension level** — a derived value from threat, known infiltration, suspicion, and active incidents (known-intelligence only, §18) — MUST drive presentation: lighting and palette (§26.3), ambient and musical audio (§26.4), and a City View indicator (§25.2). Tension MUST register during apparent calm, not only during open crisis, so the city *feels* watched before it is visibly attacked. The tension level is a deterministic representation of authoritative state and confers no authority (ADR-0012).


---

# 27. Technical architecture

## 27.1 Architecture principle

The authoritative city is a persistent simulation. Unreal Actors, Mass entities, meshes, widgets, particles, and physics bodies are representations of that simulation.

**Never reverse this relationship.** Streaming out or destroying a representation must not erase authoritative state unless an explicit gameplay command destroys the represented entity.

## 27.2 Recommended module layout

```text
Source/
  Sentinal/                # Primary game module and startup orchestration
  SentinalCore/            # IDs, time, commands, events, common types, serialization
  SentinalSimulation/      # Authoritative registries and city systems
  SentinalWorld/           # World bindings, representation tiers, traffic visuals
  SentinalUI/              # UI models, widgets, overlays, input routing
  SentinalEditor/          # Validators, asset tools, MCP extensions, editor utilities
  SentinalTests/           # Automation and functional tests
```

Dependency direction:

```text
SentinalCore
    ↑
SentinalSimulation
    ↑
SentinalWorld   SentinalUI
    ↑              ↑
        Sentinal

SentinalEditor and SentinalTests may depend on runtime modules.
Runtime modules MUST NOT depend on SentinalEditor or SentinalTests.
```

A smaller bootstrap may temporarily combine modules, but the dependency boundaries must be preserved in namespaces/folders so extraction is straightforward.

## 27.3 Runtime ownership

Recommended ownership:

- `USntSimulationSubsystem` (`UGameInstanceSubsystem`) owns the authoritative simulation instance and survives world transitions.
- `USntWorldRepresentationSubsystem` (`UWorldSubsystem`) binds the current UWorld to simulation entities.
- `USntUIModelSubsystem` exposes read-only view models and submits commands.
- Plain C++ registries and services hold high-volume state.
- UObjects and Actors are used at engine/content boundaries, not per simulation record.

Exact class names may change through an ADR, but ownership lifetime must remain equivalent.

## 27.4 API boundaries

Systems communicate through three explicit paths:

1. **Commands** — requests to change state.
2. **Queries** — read-only access/view models.
3. **Events** — immutable records of accepted state changes.

No UI, Blueprint, Actor, or faction AI may directly mutate another system’s internal arrays/maps.

Example commands:

- `CreateTransferOrder`
- `AssignVehicleToShipment`
- `BlockRoadEdge`
- `ApplyBuildingModuleDamage`
- `PlacePurchaseOrder`
- `PublishEvidence`
- `RequestEmergencyAuthority`

Each command returns accepted/rejected plus a reason code. Accepted commands produce one or more ledger events.

## 27.5 Persistent entity IDs

Implement a compact stable ID type:

```text
FSntEntityId
- uint64 Value
- 0 is invalid
- IDs are unique within a save and never reused
- equality/hash/serialization supported
```

Definition assets use stable content IDs (`FPrimaryAssetId` or an equivalent stable asset key). Runtime entity IDs and definition IDs are never interchangeable.

Human-readable serial numbers are presentation fields and not database keys.

## 27.6 Authoritative registries

Minimum registries:

- Entity metadata.
- Factions.
- Buildings and modules.
- Containers.
- Unique items.
- Cargo lots.
- Vehicles.
- Shipments.
- Orders/contracts.
- Production jobs.
- Road nodes/edges and route plans.
- Incidents.
- Evidence.
- Important people.
- Relationship state.
- Scheduled tasks.

Registries SHOULD use contiguous arrays/structures and indexed lookup suitable for high record counts. Do not create one UObject per record.

## 27.7 Simulation clock

The authoritative clock uses integer fixed steps, not render `DeltaSeconds`.

Recommended initial configuration:

- Base tick quantum: 100 ms of simulation time.
- Time represented as signed 64-bit tick count.
- Pause stops command execution and scheduled advancement except explicitly pause-safe UI/debug work.
- Speed levels advance a deterministic number of fixed ticks.
- Long-duration systems use scheduled due times and may batch safe calculations.

Suggested update frequencies:

| System | Suggested cadence |
|---|---:|
| Important route progress | 100–250 ms sim time |
| Distant route progress | 1 s sim time |
| Loading/handling | 1 s sim time |
| Production | 1–10 s sim time, event scheduled |
| Market repricing | Event-driven plus 1 min sim time |
| Faction macro decisions | 5–30 min sim time or event-driven |
| Politics/public summaries | 1 hour/day sim time or event-driven |

These values are configuration, not hardcoded gameplay constants.

## 27.8 Command processing order

Each fixed step should follow a stable order:

1. Consume validated player/AI command queue.
2. Execute due scheduled tasks.
3. Update route movement and arrivals.
4. Resolve handling/transfers.
5. Resolve production/consumption.
6. Update incidents/evidence generated this step.
7. Update faction reactions scheduled for this step.
8. Publish immutable event batch.
9. Compute/debug determinism hash in development builds.
10. Let representation/UI consume events.

Order changes require an ADR and determinism tests.

## 27.9 Randomness

- Do not use global random calls for authoritative results.
- Use named deterministic random streams seeded by campaign seed plus stable context such as system, entity, and decision sequence.
- Save stream state or derive draws in a reproducible manner.
- Visual-only randomness may be nondeterministic if it cannot affect simulation.

## 27.10 Event ledger

Each accepted change produces an immutable event with:

- Event ID.
- Simulation timestamp.
- Event type.
- Subject and actor entity IDs.
- Correlation ID linking a command/incident/transaction chain.
- Causation event ID where applicable.
- Compact typed payload.
- Visibility classification: ground truth, player-known, faction-known, public.

The ledger serves:

- Causality UI.
- Incident construction.
- Provenance.
- Debugging.
- Story triggers.
- Save diagnostics.

The save system uses snapshots as authority; the event ledger is not required to replay the entire campaign from day one.

## 27.11 Transactions and invariants

Minimum runtime invariants:

1. Every live item/lot has exactly one location.
2. Container capacity is never exceeded after commit.
3. Reserved quantity cannot be reserved twice.
4. Cargo manifest and container contents agree.
5. A route references valid connected edges.
6. A shipment’s assigned vehicle exists and is capable of carrying its committed cargo.
7. A destroyed/consumed item cannot return without an explicit restoration/debug event.
8. Ownership and possession changes are ledgered.
9. Monetary debits and credits balance against defined sources/sinks.
10. Loaded/unloaded world representations match authoritative IDs.

Development builds MUST run inexpensive invariants continuously and full audits on demand/save.

## 27.12 Definition assets vs runtime state

Use data assets for immutable definitions:

- Item definitions.
- Resource definitions.
- Vehicle definitions.
- Building definitions.
- Module definitions.
- Production recipes.
- Faction archetypes.
- Relationship effect definitions.
- Incident/storylet definitions.

Runtime mutable state lives in registries and save snapshots. Never save mutable campaign state back into content assets.

All definition assets require data validation for:

- Unique ID.
- Valid references.
- Nonnegative mass/volume/capacity.
- Valid recipe inputs/outputs.
- Valid tags.
- No circular containment definitions.
- Required presentation assets or allowed placeholder tags.

## 27.13 Gameplay Tags

Use Gameplay Tags for semantic classification, not as the sole persistent identity.

Example namespaces:

```text
Resource.Unique.Weapon
Resource.Lot.Component
Resource.Utility.Power
Resource.Service.Labor
Building.Industrial.Factory
Building.Service.Hospital
Vehicle.Cargo.Ground
Faction.Government
Faction.Corporate
Incident.CollateralDamage
Evidence.Video
Damage.Structural
Access.LoadingBay
```

Tag naming changes should be treated as schema changes once saves exist.

## 27.14 World binding

Each authoritative building/road access point/important placed object has a stable binding component or asset mapping.

Recommended component:

```text
USntWorldBindingComponent
- StableWorldEntityKey
- Optional runtime EntityId after campaign binding
- Representation role
- Stream-in/stream-out callbacks
```

Rules:

- A placed Actor never owns authoritative inventory.
- On stream-in, the representation queries and applies current state.
- On stream-out, transient visual state may be captured only through an explicit representation-to-simulation adapter.
- A missing visual Actor must not block economic simulation unless the authoritative building/access module is disabled.

## 27.15 UE 5.8 feature mapping

The following UE systems are recommended, with adapters so the simulation is not locked to experimental behavior:

| UE system | Project use | Authority rule |
|---|---|---|
| World Partition | Stream city visual cells | Never owns simulation lifetime |
| Data Layers | Organize variants, damage/repair presentation, editor workflow | Do not use as authoritative damage state |
| PCG | Non-authoritative dressing and repeatable city tools | Generated detail cannot create mutable economy IDs without baking/validation |
| MassEntity / MassGameplay | Lightweight visible traffic/crowds | Representation/cache only |
| ZoneGraph | Lane following and local traffic structure | Map to project-owned stable road edge IDs |
| StateTree | Local vehicle/agent presentation behavior | Macro faction/economy decisions remain custom deterministic systems |
| Smart Objects | Loading bays, parking, doors, service interactions | Reservations synchronize through project transaction APIs |
| Chaos Vehicles | Hero/nearby vehicle physics | Physics results feed authoritative damage/movement through adapters |
| Chaos Destruction / Geometry Collections | Short-lived visual destruction | Functional module state is authoritative; settle/deactivate debris |
| Nanite/HLOD | City rendering scalability | Visual only |
| Lumen/MegaLights or alternatives | Visual target subject to profiling | No gameplay dependency |
| CommonUI/UMG | Interface and input presentation | Submits commands; no direct state mutation |
| Enhanced Input | Camera/selection/time controls | Input only |

Before relying on any Experimental feature for shipping, create an ADR documenting fallback behavior.

## 27.16 Road graph and ZoneGraph integration

ZoneGraph handles local lane geometry/flow. The project owns a stable strategic road graph:

```text
RoadNode
- Stable ID
- Position
- Junction/access metadata

RoadEdge
- Stable ID
- From/To node
- Length
- Direction
- Capacity
- Base speed
- Allowed vehicle tags
- Current condition/blockage
- Risk and territory metadata
- ZoneGraph lane mapping
```

ZoneGraph rebuilds must not silently invalidate saved shipment routes. A cook/editor build step validates or rebuilds the mapping while preserving stable project edge IDs.

## 27.17 Vehicle representation bridge

Each persistent vehicle has authoritative:

- Entity ID and definition.
- Owner/operator.
- Mission and shipment.
- Current strategic edge/progress.
- Condition/fuel or energy state if enabled.
- Cargo container.
- Crew.
- Representation tier.

The representation bridge:

1. Selects a tier based on distance, importance, camera, and incident state.
2. Spawns/associates Mass entity or Actor.
3. Initializes from authoritative state.
4. Runs local movement/presentation.
5. Writes back only approved outputs such as reached progress marker, collision damage, or stopped state.
6. Destroys representation without destroying simulation entity.

Promotion/demotion tests are mandatory.

## 27.18 Destruction adapter

When a destructive event occurs:

1. Simulation calculates/accepts damage intent and target module.
2. Visual layer triggers Chaos/FX.
3. Physics may report additional validated impacts.
4. Simulation commits module condition, destroyed contents, casualties, road blockage, and incident events.
5. Visual debris transitions to static/instanced/removed state after settling.
6. Save stores authoritative damage state, not thousands of transient rigid bodies.

## 27.19 Threading policy

Prototype policy:

- Keep authoritative simulation single-threaded and deterministic until profiling proves a need.
- Use plain data and explicit queues so selected read-only or batch work can later move to worker tasks.
- UObject, Actor, Slate/UMG, and MCP editor interactions remain on the game thread.
- Do not add locks or background mutation speculatively.
- If moved off-thread, simulation publishes immutable snapshots/events to the game thread and never dereferences UObjects.

## 27.20 Save/load

Save format requirements:

- Versioned header with project, engine compatibility, schema version, campaign seed, timestamp, and checksums.
- Authoritative registry snapshot.
- Simulation clock and deterministic stream state.
- Pending commands/tasks.
- Active incidents, beliefs, orders, shipments, production, and routes.
- World binding state/damage state.
- Recent event ledger window and provenance summaries.
- Optional thumbnail and user metadata.

Requirements:

- Atomic save via temporary file then replace.
- Corruption detection.
- Manual and autosave slots.
- Schema migrations from the first public build onward.
- No raw Actor pointers or transient UObject paths as sole identifiers.
- Save/load round-trip must preserve an invariant hash.

## 27.21 Replay/debug determinism

Development builds SHOULD support recording:

- Campaign seed.
- Initial snapshot ID.
- Timestamped command stream.
- Periodic deterministic hashes.

This enables regression reproduction without promising a consumer replay feature.

## 27.22 UI architecture

UI reads immutable view models or query results. It must not retain mutable pointers into registries.

Recommended pattern:

- UI submits `FSntCommand`.
- Simulation responds with result/event.
- UI model subsystem caches presentation-ready summaries.
- Widgets bind to view model changes.

High-volume lists must use virtualization and stable row IDs.

## 27.23 Localization

- All player-facing text uses `FText`/localizable string tables.
- Definition assets store localization keys or `FText` fields.
- No user-facing text hardcoded in simulation logic.
- Template-generated news must support grammatical localization rather than naive string concatenation where possible.

## 27.24 Source control

Minimum:

- Git with LFS for binary assets, or Perforce if the team adopts it.
- One File Per Actor for World Partition workflows where applicable.
- Generated, Intermediate, Saved, and local Derived Data Cache excluded.
- Engine and marketplace assets must have documented licenses.
- AI changes must be made in small reviewable commits/changesets.

## 27.25 Build targets

Required early targets:

- `SentinalEditor` Development Editor.
- `Sentinal` Development game build.
- Automation test target/configuration.
- Windows packaged smoke build by the end of the POC.

A feature is not complete solely because it works in Play In Editor.

---

# 28. Performance and scalability budgets

All budgets are provisional and must be measured on a declared reference PC before vertical-slice approval.

## 28.1 Frame target

- Target: 60 FPS at 1920×1080 on the reference PC at default quality.
- Minimum acceptable strategic view: stable 30 FPS on minimum supported hardware.
- No blocking save, pathfinding, or inventory operation on a normal frame beyond agreed hitch budget.

## 28.2 Simulation budget

At normal speed on the reference PC:

- Average authoritative simulation work: ≤ 4 ms/frame equivalent.
- 95th percentile: ≤ 8 ms/frame equivalent.
- High-speed catch-up may use a bounded budget and display “simulation catching up” rather than hitching indefinitely.

## 28.3 Full-city capacity targets

Architecture stress targets, not initial content targets:

- 150 buildings.
- 14 factions.
- 100,000 unique-item/cargo-lot records combined.
- 3,000 persistent vehicle/mission records.
- 2,000 active shipments/orders combined.
- 400 visible Mass/instanced traffic entities.
- 50 simultaneous full vehicle Actors/physics representations.
- 500 named people plus population cohorts.
- 50,000 recent ledger events with summarized archival history.

## 28.4 POC stress tests

Before POC sign-off, synthetic tests must demonstrate:

- 50,000 item/lot records can be created, queried, saved, and loaded without one UObject each.
- 2,000 distant vehicles can advance route progress under budget.
- 10,000 sequential transfer transactions preserve invariants.
- Save/load round-trip completes without ID change or duplication.

## 28.5 Memory rules

- No per-record tick objects.
- No Actor/UObject per stored item.
- Avoid storing full event payload copies in every related entity.
- Use IDs and compact references.
- Cache presentation summaries only when profiled and invalidated explicitly.

---

# 29. Testing strategy

## 29.1 Test layers

### Unit/automation tests

Test pure systems without a UWorld where practical:

- ID allocation.
- Container capacity.
- Lot split/merge lineage.
- Transfer transactions.
- Route planning.
- Production blocking/completion.
- Price calculation.
- Relationship effects.
- Evidence/belief update.
- Serialization migration.

### Integration tests

- Production creates real output records.
- Output is reserved, packed, loaded, moved, unloaded, and consumed.
- Road blockage triggers reroute/delay.
- Building damage changes capability.
- Incident creates correct attribution/evidence.
- Save/load preserves active shipment.

### Functional map tests

Use dedicated small test maps with deterministic fixtures and no final art.

### Soak tests

Run accelerated city simulation for multiple in-game days and assert:

- No orphaned items.
- No negative inventory.
- No invalid routes.
- No unbounded event/notification growth.
- No faction action spam.
- Stable memory.

### Performance tests

Record simulation, game thread, render thread, pathfinding, save/load, and representation counts.

## 29.2 Required invariant audit command

Provide a development command similar to:

```text
Snt.Sim.AuditAll
```

It returns pass/fail and a machine-readable report. Any failure marks the current save invalid for milestone acceptance.

## 29.3 Determinism test

Given identical:

- Initial snapshot.
- Campaign seed.
- Command sequence.
- Fixed-step count.

The authoritative state hash must match across repeated runs of the same build and platform.

## 29.4 Test data

Tests use stable definition fixtures under a dedicated test content path. Production content changes must not silently alter low-level unit expectations.

---

# 30. Observability and developer tools

Required development tools:

- Simulation clock/status panel.
- Registry counts and memory estimates.
- Entity lookup by ID.
- Item provenance browser.
- Container tree viewer.
- Transfer transaction viewer.
- Route graph visualizer and path cost breakdown.
- Vehicle representation-tier overlay.
- Faction decision inspector.
- Incident causality graph.
- Evidence/knowledge visibility inspector.
- Event ledger filter/export.
- Save snapshot hash comparison.
- Synthetic load generator.

Useful console command families:

```text
Snt.Sim.*
Snt.Entity.*
Snt.Inventory.*
Snt.Route.*
Snt.Vehicle.*
Snt.Faction.*
Snt.Incident.*
Snt.Save.*
Snt.Debug.*
```

Developer tools must clearly distinguish commands that mutate state from read-only inspection.

---

# 31. Project and content conventions

## 31.1 C++ naming

- Project prefix: `Snt` / `SNT` as appropriate.
- Follow Unreal naming conventions for `U`, `A`, `F`, `E`, `I`, and `T` types.
- Do not encode ownership in raw pointer names; prefer Unreal pointer wrappers at UObject boundaries.
- Use explicit enums/status types instead of magic booleans.

## 31.2 Asset naming

Suggested prefixes:

| Asset | Prefix |
|---|---|
| Blueprint Actor | `BP_` |
| Widget Blueprint | `WBP_` |
| Data Asset | `DA_` |
| Primary Data Asset definition | `PDA_` |
| Data Table | `DT_` |
| Static Mesh | `SM_` |
| Skeletal Mesh | `SK_` |
| Material | `M_` |
| Material Instance | `MI_` |
| Texture | `T_` |
| Niagara System | `NS_` |
| StateTree | `ST_` |
| PCG Graph | `PCG_` |
| Gameplay Tag config/data | descriptive project convention |
| Test map | `TST_` |

## 31.3 Content folders

```text
Content/Sentinal/
  Core/
  Definitions/
    Buildings/
    Factions/
    Items/
    Resources/
    Vehicles/
    Recipes/
    Incidents/
  World/
    Maps/
    Buildings/
    Roads/
    DataLayers/
    PCG/
  Vehicles/
  UI/
  FX/
  Audio/
  Dev/
    Debug/
    TestContent/
  Tests/
```

Third-party content must remain isolated under its vendor/plugin folder and never be silently moved into project-authored folders.

## 31.4 Code standards

- C++ owns authoritative simulation rules.
- Blueprints may orchestrate presentation and authored content, not high-volume core economy logic.
- No Blueprint tick for economic systems.
- No direct registry mutation from Blueprint.
- Use `ensure`/checked development assertions for impossible invariant states; handle expected gameplay failures through result codes.
- Public APIs require comments describing authority, lifetime, and thread assumptions.
- Avoid premature generic frameworks; implement the smallest reusable service that satisfies the next milestone.

---

# 32. Unreal MCP and AI-agent operating contract

## 32.1 Purpose

Unreal MCP is development tooling. It may help an AI agent inspect and modify assets, levels, Blueprints, materials, tests, and project configuration. It is not a shipping gameplay dependency.

## 32.2 Security and connection rules

- Keep the MCP server bound to the local machine/loopback.
- Do not expose it to a network or public interface.
- Do not store credentials in project files or agent prompts.
- The official UE 5.8 MCP integration is Experimental; all automated actions require source-control review.
- MCP editor tool calls must be issued serially. Agents must not send overlapping Unreal editor tool invocations.

## 32.3 Setup baseline

Project setup should document:

1. Enable the Unreal MCP plugin and its required Toolset Registry dependency.
2. Configure local auto-start or start on demand.
3. Generate the supported client configuration from Unreal Editor.
4. Launch the AI client from the project/workspace root.
5. Verify the agent can inspect the project before allowing write operations.

Do not commit user-specific absolute paths or secrets.

## 32.4 Agent task protocol

For every task, the AI agent must:

1. Read this PRD and relevant ADRs.
2. State the task ID and acceptance criteria it will satisfy.
3. Inspect existing code/assets before creating replacements.
4. Make the smallest coherent change.
5. Build/compile after a small batch of C++ changes.
6. Run relevant automated/functional tests.
7. Run data validation for changed assets.
8. Review source-control diff.
9. Report changed files/assets, tests, results, and remaining risks.
10. Stop on invariant failure, compile failure it cannot resolve safely, or ambiguous destructive action.

## 32.5 Agent prohibitions

An AI agent MUST NOT:

- Upgrade Unreal Engine or plugins without an approved ADR.
- Add a marketplace/third-party plugin without license and architecture approval.
- Delete or bulk rename assets without a reversible plan and reference scan.
- Create one Actor/UObject per stored item.
- Make an Actor authoritative over persistent simulation state.
- Mutate inventory outside the transfer transaction service.
- Replace deterministic logic with an LLM call.
- Disable tests, assertions, source control, or data validation to make a task appear complete.
- Edit generated engine files or `Intermediate` output as a solution.
- Commit secrets, local MCP configuration containing private data, or machine-specific paths.
- Produce final art in place of missing system functionality during the POC.
- Expand task scope merely because MCP makes it easy to generate many assets.

## 32.6 Safe editor modification rules

Before a destructive or broad editor operation:

- Inspect references.
- Use source-control checkpoint/branch or an Unreal Sandbox if the team has approved that workflow.
- Duplicate critical assets for experiments where appropriate.
- Save only intended packages.
- Re-open or reload the affected asset/map to verify persistence.
- Run map check and data validation.

## 32.7 MCP extension policy

Custom MCP tools may be added for safe project operations such as:

- Read-only simulation inspection.
- Creating validated definition assets from schemas.
- Running specific tests.
- Generating test fixtures.
- Exporting event/route reports.

Any state-mutating custom MCP tool must:

- Validate inputs.
- Support dry-run where practical.
- Return machine-readable results.
- Be transactional or clearly report partial failure.
- Never bypass project commands/transactions.

## 32.8 Agent completion report template

```markdown
## Task <ID> — <Title>

### Implemented
- ...

### Changed
- Source/...
- Content/...

### Tests
- <test>: PASS/FAIL

### Validation
- Build: PASS/FAIL
- Data validation: PASS/FAIL
- Invariant audit: PASS/FAIL/Not applicable

### Notes / risks
- ...
```

---

# 33. Definition of Done

A task is done only when all applicable items are true:

- Acceptance criteria are demonstrably met.
- Project compiles in Development Editor.
- Relevant automation tests pass.
- Relevant functional map test passes.
- No new invariant violation.
- No unexplained warnings/errors in touched systems.
- Save schema/version impact is handled.
- Debug visibility exists for new authoritative state.
- Data assets validate.
- Player-facing text is localizable.
- Performance impact is measured for high-volume code.
- No prohibited authority boundary is crossed.
- Source-control diff is limited to intentional files/assets.
- Documentation/ADR is updated when architecture changed.
- A packaged smoke test is completed when required by the milestone.

“Works once in PIE” is not Done.


---

# 34. Development milestones

## M0 — Project bootstrap

### Objective

Create a clean, buildable UE 5.8 project with enforceable architecture and test infrastructure.

### Scope

- Pin Unreal Engine 5.8.x version for the branch.
- Configure source control and binary asset handling.
- Create runtime/editor/test module skeletons.
- Enable only approved engine plugins.
- Configure Gameplay Tags and Asset Manager baseline.
- Add automation smoke test.
- Add CI or repeatable local build scripts.
- Document Unreal MCP local setup.
- Create ADR folder and initial architecture ADR.

### Exit criteria

- Clean checkout opens and compiles.
- Automation smoke test runs from command line.
- Empty development map packages successfully for Windows.
- MCP can inspect the project locally, but no custom mutating tools are required.

## M1 — Living Cargo Proof of Concept

### Objective

Prove physical continuity, logistics, production, route disruption, consequences, and save/load in one small district.

### Scope

- Persistent IDs and registries.
- Fixed-step simulation.
- Commands/events.
- Buildings and containers.
- Unique rifles and component lots.
- Transfer transactions.
- Production recipe/job.
- Road graph and route planning.
- Persistent cargo trucks.
- Tiered vehicle representation.
- Loading/unloading.
- Shipment route and reroute.
- One damage/incident chain.
- Basic price and faction reaction.
- Basic UI/debug inspectors.
- Save/load and determinism tests.

### Exit criteria

All acceptance criteria in Section 36 pass in Editor and packaged Development build.

## M2 — Living District Vertical Slice

### Objective

Prove that several connected systems create repeatable player decisions and stories in a polished small district.

### Target content

- 25–35 meaningful buildings.
- Player plus 5–6 factions.
- 4–6 resource/production chains.
- 50–150 visible purposeful traffic entities.
- Multiple routes and chokepoints.
- Basic government funding/authority.
- Claims, evidence, beliefs, and media templates.
- First alien infiltration actions.
- Repair and construction logistics.
- District confidence and public-service capacity.
- Polished city HUD and inspectors.
- Authored 30–60 minute vertical-slice scenario.

### Exit criteria

A new player can understand, track, and influence a complete systemic crisis without developer explanation. The vertical slice sustains at least 60 minutes of coherent play and recovers from expected disruptions.

## M3 — Crisis simulation alpha

### Objective

Turn the district simulation into an autonomous campaign-capable city layer.

### Scope

- Expanded faction macro-AI.
- Political reviews, emergency authority, and compensation.
- Multi-stage infiltration.
- Investigations and cases.
- Household/workplace cohorts.
- Hospitals, police, repair, utilities, and imports.
- Story Director with pressure budget.
- Multiple districts or expanded city footprint.
- Organization staffing, vehicles, procurement, research baseline.

## M4 — Real-time combat integration

### Objective

Add RTS-style combat with tactical pause using the same items, people, buildings, evidence, and incidents.

### Scope

- Squad selection and orders.
- Movement, cover, line of sight, targeting.
- Persistent weapon/ammunition integration.
- Civilian and property risk.
- Combat damage adapters.
- Post-combat evidence, salvage, casualties, and claims.
- Exterior encounter first; interior solution selected through ADR.

## M5 — Full-city alpha

### Objective

Reach feature-complete campaign systems with placeholder-to-production content.

### Scope

- 4–6 districts.
- 10–14 major factions.
- Campaign arc and endgame.
- Full economy/logistics resource set selected by design value.
- Performance at capacity targets.
- Save migrations and long-campaign soak tests.

## M6 — Beta and release readiness

### Objective

Content completion, balancing, optimization, accessibility, localization readiness, compatibility, and quality assurance.

---

# 35. Living Cargo POC specification

## 35.1 POC product question

> Can the player watch one real chain of goods move through a city, suffer a physical disruption, and produce understandable economic and political consequences without any authoritative teleportation?

If the answer is not clearly yes, the project must not expand into tactical combat or a larger city.

## 35.2 POC map

One compact test district containing a loop road, one alternate route, one critical bridge/edge, loading areas, and 10–12 greybox buildings.

Required buildings:

1. **Sentinal Headquarters** — destination armory and player budget.
2. **Civic Administration** — government owner/oversight.
3. **Aegis Components Plant** — produces industrial component lots.
4. **Aegis Arms Factory** — consumes components and produces individual rifles.
5. **MetroLog Freight Depot** — owns/dispatches trucks.
6. **Central Warehouse** — intermediate storage.
7. **Police Armory** — competing rifle demand.
8. **City Hospital** — receives casualties/service pressure.
9. **Power Substation** — supplies simplified power capacity.
10. **Construction Yard** — stores repair material lots.
11. **Residential Block** — occupancy/civilian exposure.
12. **Media Office** — optional but recommended for public evidence/narrative display.

Final names are placeholders and must remain original.

## 35.3 POC factions

- **Sentinal** — player organization.
- **City Administration** — charter, funding, roads, claims.
- **Aegis Industrial** — owns component and arms plants.
- **MetroLog Cooperative** — owns freight depot and trucks.

Police, hospital, and media may initially be city-owned building functions rather than separate autonomous factions.

## 35.4 POC resources

Required:

- `IndustrialComponents` — stackable cargo lot.
- `Rifle` — unique item instance with serial number.
- `RifleCrate` — container capable of holding rifle instances.
- `ConstructionMaterial` — stackable repair lot.
- `Credits` — account value.
- `LaborCapacity` and `PowerCapacity` — simplified service capacities.

Optional only after required acceptance passes:

- Ammunition lots.
- Medical supplies.
- Fuel/energy.

## 35.5 POC vehicles

- `Truck_01` owned by MetroLog.
- `Truck_02` owned by MetroLog.
- 6–20 lightweight ambient trips for visual traffic.

Each truck has a persistent cargo container and route mission. Truck cargo must be inspectable while the truck is offscreen and while represented as an Actor.

## 35.6 POC production

Recipe:

```text
Input:  1 IndustrialComponents per rifle
        LaborCapacity
        PowerCapacity
Time:   configurable
Output: 1 unique Rifle item with serial and batch reference
```

The factory creates output into a real output container. A packing job moves rifles into a crate through transfer transactions.

## 35.7 POC scenario

### Initial state

- Sentinal places an order for 20 rifles.
- Police Armory has an existing lower-priority order, creating visible demand pressure.
- Arms Factory lacks enough components.
- Components Plant has or produces the required component lot.
- MetroLog accepts a component shipment.

### Normal chain

1. Components are reserved at Components Plant.
2. Truck_01 travels to the loading bay.
3. Loading begins and takes visible simulation time.
4. Cargo lot moves into Truck_01’s cargo container.
5. Truck departs on a planned route over the bridge.
6. Cargo reaches Arms Factory and unloads.
7. Production creates 20 unique rifles.
8. Rifles are packed into a crate.
9. Truck_02 loads the crate.
10. The crate travels to Sentinal HQ.
11. Rifles unload into the Sentinal armory.
12. Payment/accounting and order completion occur.

### Disruption chain

A deterministic POC command or authored trigger creates an alien-linked interception near the bridge. Sentinal’s simulated response prevents loss of the truck but damages the bridge and causes casualties/property damage.

Required consequences:

1. Bridge road edge becomes blocked or degraded.
2. Active routes using the edge invalidate.
3. Truck reroutes if an alternative exists, otherwise waits with reason.
4. ETA increases.
5. Arms Factory runs out of components and pauses.
6. Rifle availability falls and quoted price rises with an inspectable breakdown.
7. A City Administration incident/claim opens.
8. Aegis gains grievance because its order/production is harmed.
9. Sentinal gains some respect for protecting the shipment but loses trust or political support for collateral damage, according to evidence.
10. Evidence identifies the alien-linked attacker and Sentinal weapon effect with separate causal contributions.
11. Construction material is ordered and physically delivered to repair the bridge.
12. Repair restores the edge and future route costs.

The trigger does not need tactical combat. It must use normal commands/events rather than directly editing UI values.

## 35.8 Required POC UI

### Always-visible HUD

- Simulation time and speed.
- Sentinal credits/funding.
- Critical alert count.
- Selected entity summary.

### City interaction

- Select buildings and trucks.
- Toggle road status/route overlay.
- Track a shipment.
- Show loading/unloading progress.
- Show blocked edge and reroute.

### Inspectors

- Building: owner, modules, inventory, production state, blockers.
- Vehicle: owner, mission, route, cargo manifest, ETA, representation tier in debug.
- Item/lot: definition, owner, exact location, provenance.
- Shipment: lifecycle, cargo, origin/destination, route, delays.
- Incident: timeline, damage, casualties, evidence, perceived responsibility.
- Faction: relationship axes and recent contributing events.

### Debug-only

- Ground truth toggle.
- Entity IDs.
- Container tree.
- Event correlation chain.
- Full invariant audit.

## 35.9 POC exclusions

- Final art.
- Tactical combat.
- Named agent roster.
- Full citizen schedules.
- Elections.
- Full utility networks.
- Aircraft.
- Complex black market.
- Runtime LLM dialogue.
- Full structural collapse simulation.

---

# 36. Living Cargo POC acceptance criteria

## AC-01 — Persistent creation

When production completes, exactly 20 unique rifle records exist with unique IDs and serial numbers, correct factory/batch provenance, and an authoritative output location.

## AC-02 — Atomic packing

Packing moves the same rifle IDs into a rifle crate. No rifle remains simultaneously in the factory output and crate. Cancellation/interruption leaves a valid recoverable state.

## AC-03 — Physical loading

The crate or component lot does not enter a truck until the truck reaches a valid loading access point and the loading timer completes. The truck’s manifest and cargo container agree.

## AC-04 — Route continuity

A departing truck has a valid route and continuously increasing strategic progress. Selecting it shows its current edge, destination, ETA, and cargo while on- or offscreen.

## AC-05 — Representation continuity

Promoting a truck from record-only/lightweight state to Actor and demoting it again preserves ID, route progress, condition, mission, and cargo exactly.

## AC-06 — Road disruption

Blocking the bridge invalidates affected routes. Vehicles either calculate a connected alternative or enter a waiting state with a specific reason. They do not cross the blocked edge.

## AC-07 — Production consequence

Late components cause the Arms Factory to enter `WaitingInputs` or `Paused`, identifying the missing lot/resource and expected shipment.

## AC-08 — Price consequence

Rifle quote changes due to reduced stock/increased freight risk. The UI shows each factor and links to the relevant disruption/stock state.

## AC-09 — Incident and attribution

The disruption creates an incident with true causal events, damage, casualties/losses, authorization context, and at least two evidence records. City and Aegis reactions use their known evidence rather than omniscient truth.

## AC-10 — Relationship consequence

At least two relationship axes change for at least two factions, with a visible explanation referencing the incident and dependency.

## AC-11 — Physical repair

Bridge repair cannot start without construction material and repair capacity. Material is reserved, loaded, transported, unloaded, and consumed by the repair job before the road edge restores.

## AC-12 — Save/load

Saving with a truck mid-route and a production job blocked, then loading, restores:

- The same IDs.
- The same cargo/container state.
- Route progress within fixed-step precision.
- Production blocker.
- Incident/evidence.
- Relationship state.
- Pending repair shipment.

The post-load full invariant audit passes.

## AC-13 — Determinism

Two runs from the same snapshot, seed, and command stream produce the same authoritative hash at designated checkpoints.

## AC-14 — Stress

Synthetic stress tests meet Section 28.4 without per-item UObjects/Actors and without invariant failures.

## AC-15 — Packaged build

The complete scenario runs in a packaged Windows Development build, not only PIE.

## AC-16 — Explainability

A tester can answer these questions using only the UI:

- Where are the ordered rifles now?
- Why is production stopped?
- Why did the price increase?
- Why is the government upset?
- What evidence connects the attack and damage?
- What is needed to repair the bridge?

---

# 37. Initial implementation backlog

Priority legend:

- **P0** — blocks all later work.
- **P1** — required for Living Cargo POC.
- **P2** — useful immediately after POC.

## Foundation

| ID | Priority | Task | Depends on | Acceptance summary |
|---|---|---|---|---|
| SNT-000 | P0 | Repository, UE 5.8 pin, ignore/LFS, build README | — | Clean checkout opens/builds |
| SNT-001 | P0 | Create module skeleton and dependency rules | SNT-000 | Editor target compiles; no circular dependency |
| SNT-002 | P0 | Automation smoke-test harness and command-line runner | SNT-001 | One passing test visible in report |
| SNT-003 | P0 | Logging categories, config assets, dev settings | SNT-001 | Runtime config loads; logs are categorized |
| SNT-004 | P0 | `FSntEntityId`, allocator, metadata registry | SNT-002 | IDs unique, serializable, never reused |
| SNT-005 | P0 | Fixed-step clock, command queue, deterministic scheduler | SNT-004 | Pause/speeds and fixed ordering tested |
| SNT-006 | P0 | Typed immutable event ledger with correlation/causation | SNT-005 | Accepted command emits queryable events |
| SNT-007 | P0 | Definition asset base, Asset Manager registration, validation | SNT-001 | Test definitions load by stable IDs |
| SNT-008 | P0 | Snapshot/save header and registry serialization framework | SNT-004 | Empty simulation round-trip hash matches |
| SNT-009 | P0 | Invariant audit framework and machine-readable report | SNT-004 | Intentional fixture failure is detected |

## Inventory and physical resources

| ID | Priority | Task | Depends on | Acceptance summary |
|---|---|---|---|---|
| SNT-100 | P1 | Resource/item definition schemas | SNT-007 | Unique and lot definitions validate |
| SNT-101 | P1 | Container registry and capacity rules | SNT-004, SNT-100 | Nested contents/location invariant passes |
| SNT-102 | P1 | Unique item instance registry and serial generation | SNT-101 | Items have stable ID/location/provenance |
| SNT-103 | P1 | Cargo lot split/merge with lineage | SNT-101 | Quantity conserved; lineage inspectable |
| SNT-104 | P1 | Reservation and transfer transaction service | SNT-101, SNT-006 | Atomic lifecycle and rollback tests pass |
| SNT-105 | P1 | Provenance/history query service | SNT-102, SNT-103, SNT-006 | Item/lot history traces origin to current location |
| SNT-106 | P1 | Inventory stress and fuzz tests | SNT-104 | 10,000 transactions preserve invariants |

## Buildings and world binding

| ID | Priority | Task | Depends on | Acceptance summary |
|---|---|---|---|---|
| SNT-200 | P1 | Building/module definitions and runtime registry | SNT-007, SNT-004 | Buildings exist without world Actors |
| SNT-201 | P1 | Building containers and access points | SNT-200, SNT-101 | Loading access resolves to container |
| SNT-202 | P1 | World binding component and stream lifecycle | SNT-200 | Stream out/in preserves state |
| SNT-203 | P1 | Functional module capability aggregation | SNT-200 | Disabled module changes capability query |
| SNT-204 | P1 | Damage/repair command and state machine | SNT-203, SNT-006 | Damage and repair events transition correctly |

## Roads, vehicles, and shipments

| ID | Priority | Task | Depends on | Acceptance summary |
|---|---|---|---|---|
| SNT-300 | P1 | Stable strategic road graph schema and editor fixture | SNT-007 | Connected graph validates stable IDs |
| SNT-301 | P1 | Deterministic route planner with cost breakdown | SNT-300, SNT-002 | Finds best route; reports no-route reason |
| SNT-302 | P1 | Vehicle definitions/runtime registry/cargo container | SNT-101, SNT-300 | Vehicle exists and owns valid cargo container |
| SNT-303 | P1 | Shipment entity and lifecycle | SNT-104, SNT-302 | Shipment binds manifest, vehicle, route |
| SNT-304 | P1 | Fixed-step strategic vehicle movement | SNT-301, SNT-303, SNT-005 | Progress/arrival deterministic |
| SNT-305 | P1 | Road blockage, route invalidation, reroute/wait states | SNT-304, SNT-204 | Affected vehicle never crosses blocked edge |
| SNT-306 | P1 | Vehicle representation manager and Actor adapter | SNT-304, SNT-202 | Promotion/demotion continuity test passes |
| SNT-307 | P1 | Loading/unloading handling jobs and access reservation | SNT-201, SNT-303, SNT-104 | Cargo moves only after valid timed handling |
| SNT-308 | P2 | Mass/ZoneGraph ambient traffic adapter | SNT-300, SNT-306 | Visible ambient trips have origin/destination |

## Production and economy

| ID | Priority | Task | Depends on | Acceptance summary |
|---|---|---|---|---|
| SNT-400 | P1 | Production recipe definitions and validation | SNT-100, SNT-200 | Rifle recipe validates inputs/outputs |
| SNT-401 | P1 | Production job scheduler and blocking reasons | SNT-400, SNT-104, SNT-005 | Wait/run/complete deterministic |
| SNT-402 | P1 | Order/contract records and fulfillment links | SNT-303, SNT-401 | Order traces to production and shipment |
| SNT-403 | P1 | Faction/player accounts and paired payment entries | SNT-006 | Payment balances and failure reason visible |
| SNT-404 | P1 | Bounded pricing model with factor breakdown | SNT-401, SNT-402 | Scarcity/risk changes quote explainably |

## Factions, incidents, and evidence

| ID | Priority | Task | Depends on | Acceptance summary |
|---|---|---|---|---|
| SNT-500 | P1 | Faction definitions/runtime ownership | SNT-007, SNT-200, SNT-403 | Faction owns buildings/accounts/vehicles |
| SNT-501 | P1 | Multi-axis relationship state and effect application | SNT-500, SNT-006 | Effects reference causal events |
| SNT-502 | P1 | Incident record and causal event linking | SNT-204, SNT-006 | Damage events build incident timeline |
| SNT-503 | P1 | Evidence records, visibility, and faction knowledge | SNT-502, SNT-500 | Different factions know different evidence |
| SNT-504 | P1 | Perceived attribution and basic reaction rules | SNT-501, SNT-503 | Reactions use known evidence and interests |
| SNT-505 | P2 | Faction macro-AI utility framework and inspector | SNT-500 | Deterministic decision and explanation |

## UI and debug tools

| ID | Priority | Task | Depends on | Acceptance summary |
|---|---|---|---|---|
| SNT-600 | P1 | City HUD, selection, time controls | SNT-005, SNT-202 | Player can select and control time |
| SNT-601 | P1 | Generic entity inspector/view-model framework | SNT-600 | Read-only stable view model updates |
| SNT-602 | P1 | Building/inventory/production inspector | SNT-601, SNT-401 | Blockers and contents visible |
| SNT-603 | P1 | Vehicle/shipment route inspector | SNT-601, SNT-303 | Cargo, ETA, route, status visible |
| SNT-604 | P1 | Item/lot provenance inspector | SNT-601, SNT-105 | Origin-to-current history visible |
| SNT-605 | P1 | Incident/evidence/faction reaction inspector | SNT-601, SNT-504 | Truth/known views and causes visible |
| SNT-606 | P1 | Event feed and auto-pause rules | SNT-600, SNT-006 | Critical events pause/filter correctly |
| SNT-607 | P1 | Road/route/status debug overlays | SNT-300, SNT-603 | Edge IDs/cost/blockage rendered |
| SNT-608 | P1 | Invariant and determinism debug panel | SNT-009, SNT-005 | Audit/hash available in development build |

## POC content and end-to-end validation

| ID | Priority | Task | Depends on | Acceptance summary |
|---|---|---|---|---|
| SNT-700 | P1 | Greybox POC district and stable world bindings | SNT-200, SNT-300 | Required buildings/roads validate |
| SNT-701 | P1 | POC definitions: factions, resources, vehicles, recipe | SNT-100, SNT-400, SNT-500 | All data validation passes |
| SNT-702 | P1 | Normal rifle supply-chain scenario | SNT-307, SNT-401, SNT-402 | End-to-end order completes physically |
| SNT-703 | P1 | Deterministic bridge/interdiction incident trigger | SNT-305, SNT-502 | Disruption chain uses normal commands/events |
| SNT-704 | P1 | Repair-material and bridge repair chain | SNT-204, SNT-307, SNT-401 | Physical repair acceptance passes |
| SNT-705 | P1 | POC save/load integration and migration v1 | SNT-008, all POC systems | Mid-route round-trip audit passes |
| SNT-706 | P1 | End-to-end functional automation test | SNT-702–705 | AC-01 through AC-14 automated where practical |
| SNT-707 | P1 | Synthetic capacity/performance test | SNT-106, SNT-304 | Section 28.4 report produced |
| SNT-708 | P1 | Packaged Windows Development smoke scenario | SNT-706 | AC-15 passes |

## Editor/AI tooling

| ID | Priority | Task | Depends on | Acceptance summary |
|---|---|---|---|---|
| SNT-800 | P1 | Project data-validation command and report | SNT-007 | CLI/editor report catches invalid fixture |
| SNT-801 | P2 | Read-only simulation inspection MCP tools | SNT-009, SNT-105 | Agent can query entity/provenance without mutation |
| SNT-802 | P2 | Safe definition-asset creation MCP tool with dry-run | SNT-800 | Validated asset created; bad input rejected |

---

# 38. Required implementation sequence

The AI/team should execute in this order unless an ADR changes dependencies:

1. SNT-000 through SNT-003.
2. SNT-004 through SNT-009.
3. SNT-100 through SNT-106.
4. SNT-200 through SNT-204.
5. SNT-300 through SNT-307.
6. SNT-400 through SNT-404.
7. SNT-500 through SNT-504.
8. SNT-600 through SNT-608 in parallel with POC integration where safe.
9. SNT-700 through SNT-708.
10. Only then begin M2 expansion or tactical combat.

Do not begin with city art, Mass traffic crowds, or combat. They can demonstrate activity while hiding a broken authority model.

---

# 39. Data schema baseline

These are logical schemas. Exact Unreal declarations may evolve, but required information and authority boundaries must remain.

## 39.1 Entity metadata

```text
EntityMetadata
- EntityId
- EntityType
- DefinitionId
- CreatedAt
- DestroyedAt (optional)
- DisplayNameKey / generated serial
- Flags
```

## 39.2 Location reference

```text
EntityLocation
- Kind: Container | Equipped | World | Processing | Terminal
- ParentEntityId (container/carrier/building/person/job as applicable)
- Slot/AccessKey (optional)
- WorldBindingKey or Transform (only for World kind)
- LastChangedEventId
```

## 39.3 Unique item

```text
UniqueItemState
- EntityId
- DefinitionId
- SerialNumber
- ManufacturerFactionId
- ProductionBatchId
- LegalOwnerFactionId
- PossessorEntityId
- Location
- Condition
- Attachment/loaded-content container IDs
- EvidenceFlags
- CreatedByEventId
```

## 39.4 Cargo lot

```text
CargoLotState
- EntityId
- ResourceDefinitionId
- Quantity
- Unit
- BatchId
- Quality/condition
- LegalOwnerFactionId
- PossessorEntityId
- Location
- ParentLotIds / lineage summary
- Expiry/contamination fields when applicable
```

## 39.5 Container

```text
ContainerState
- EntityId
- Definition/role
- OwnerEntityId
- Location
- MassCapacity
- VolumeCapacity
- SlotCapacity
- Allowed/blocked tags
- Content entity IDs
- Active reservation IDs
- Security/access state
```

## 39.6 Transfer transaction

```text
TransferState
- TransactionId
- SourceContainerId
- DestinationContainerId
- Item IDs and/or lot quantities
- RequesterEntityId
- HandlerEntityId
- State
- RequestedAt / DueAt / CompletedAt
- Reservation IDs
- CorrelationId
- FailureReason
```

## 39.7 Building

```text
BuildingState
- EntityId
- DefinitionId
- WorldBindingKey
- OwnerFactionId
- TenantFactionIds
- DistrictId
- Module entity/state records
- Container IDs
- Access point IDs
- Occupancy/service values
- Utility availability
- Security/surveillance
- Political importance
- Infiltration ground-truth state
- Known suspicion references
```

## 39.8 Vehicle

```text
VehicleState
- EntityId
- DefinitionId
- OwnerFactionId
- OperatorFactionId
- CargoContainerId
- Crew entity IDs
- Condition
- Mission/ShipmentId
- RoutePlanId
- CurrentEdgeId
- EdgeProgress
- MovementState
- RepresentationTier
- LastWorldTransform (presentation handoff)
```

## 39.9 Route plan

```text
RoutePlan
- RoutePlanId
- VehicleId
- OriginNodeId
- DestinationNodeId
- OrderedEdgeIds
- GraphVersion
- CurrentIndex
- CostBreakdown
- PlannedAt
- InvalidatedReason
```

## 39.10 Shipment

```text
ShipmentState
- EntityId
- Order/ContractIds
- OriginAccessId
- DestinationAccessId
- Cargo reservation/manifest IDs
- CarrierFactionId
- VehicleId
- RoutePlanId
- State
- Priority
- Deadline
- Risk/insurance
- Delay reasons
- CorrelationId
```

## 39.11 Production job

```text
ProductionJobState
- EntityId
- RecipeDefinitionId
- Building/ModuleId
- OwnerFactionId
- Input reservation IDs
- Output destination container
- Labor/power requirements
- Progress ticks
- State
- Blocking reasons
- OrderId
- CorrelationId
```

## 39.12 Faction relationship

```text
FactionRelationshipState
- FromFactionId
- ToFactionId
- Trust
- Respect
- Fear
- Dependency
- IdeologicalAlignment
- Grievance
- PublicPressure
- Recent effect/event references
```

All axes use documented bounded ranges, preferably fixed-point or integers for deterministic accumulation.

## 39.13 Incident

```text
IncidentState
- EntityId
- Type
- OpenedAt / ClosedAt
- Location/Building/District
- Involved entity/faction IDs
- Causal event IDs
- Casualties
- Property/service/cargo losses
- Authorization context
- Evidence IDs
- True attribution distribution
- Per-faction perceived attribution
- Claims/investigation state
- Resolution
```

## 39.14 Evidence

```text
EvidenceState
- EntityId
- EvidenceType
- Claim/subject IDs
- Source entity/faction
- Reliability
- Authenticity state
- Chain-of-custody holder/container
- CreatedAt
- KnownBy faction/player IDs
- Public state
- Supports/refutes attribution weights
```

## 39.15 Ledger event

```text
LedgerEvent
- EventId
- SimTimestamp
- EventType
- ActorEntityId
- SubjectEntityIds
- CorrelationId
- CausationEventId
- Visibility classification
- Typed payload
```

---

# 40. Baseline balancing models

All formulas are starting points and must be data-driven.

## 40.1 Route edge cost

```text
EdgeCost = BaseTravelTime
         × CongestionMultiplier
         × ConditionMultiplier
         × RiskMultiplier
         × RestrictionMultiplier
         + CheckpointDelay
```

A blocked edge has infinite cost unless a vehicle capability explicitly permits traversal.

## 40.2 Scarcity factor

```text
StockCover = AvailableQuantity / ExpectedDailyDemand
ScarcityMultiplier = bounded curve decreasing toward 1 as StockCover rises
```

Use a smooth bounded curve; avoid division spikes at zero. Emergency imports set a maximum practical scarcity ceiling.

## 40.3 Price quote

```text
QuotedPrice = BasePrice
            × ScarcityMultiplier
            × FreightMultiplier
            × RiskMultiplier
            × RelationshipMultiplier
            × PolicyMultiplier
            × UrgencyMultiplier
```

UI displays each multiplier.

## 40.4 Building capability

```text
Capability = BaseCapacity
           × ModuleConditionFactor
           × UtilityAvailability
           × LaborAvailability
           × AccessAvailability
           × Security/contamination modifiers
```

Each zero/low factor must have a named blocker.

## 40.5 Relationship effect

An event creates explicit axis deltas based on:

- Direct loss/benefit.
- Believed responsibility.
- Evidence confidence.
- Ideological interpretation.
- Dependency.
- Mitigation/compensation.
- Recency and repeated pattern.

Do not infer all axes from one hidden reputation score.

## 40.6 Attribution confidence

Per faction:

```text
AttributionWeight(actor) = PriorBelief
                         + Σ(EvidenceWeight × SourceTrust × AuthenticityBelief)
                         + SelfInterestBias
                         + IdeologyBias
```

Normalize for presentation. Ground truth remains separate.

---

# 41. Risk register

| Risk | Impact | Mitigation |
|---|---|---|
| Over-simulation consumes years without improving play | Critical | Detail earns its cost rule; gate expansion behind POC and vertical slice |
| Actor/UObject explosion | Critical | Plain-data registries; representation tiers; stress tests early |
| “Physical objects” feel abstract despite records | High | Visible loading, real trucks/routes, inspectable manifests/provenance, no teleport UI |
| Full physics/destruction destabilizes saves/performance | High | Functional module authority; short-lived Chaos; settled debris state |
| Traffic looks real but is economically fake | High | Purpose and manifest required for identified freight/emergency vehicles |
| World streaming loses state | Critical | Simulation lifetime independent of UWorld cells; binding tests |
| ZoneGraph rebuild breaks save routes | High | Project-owned stable road IDs and mapping validation |
| Save schema becomes impossible to migrate | High | Version from first save; explicit migrations; no Actor pointers |
| Determinism breaks under frame rate/time acceleration | High | Integer fixed step, deterministic streams, command recording/hash tests |
| Faction AI appears random or unfair | High | Known-information model, utility inspector, event explanations |
| UI cannot explain system chains | Critical | “Why?” requirement and causal event ledger are milestone criteria |
| Economy deadlocks after destruction | High | Emergency imports, stockpiles, repair paths, bounded scarcity |
| Alien infiltration becomes a hidden arbitrary meter | High | Anomalies, evidence, concrete actions, truth/belief separation |
| AI agent creates uncontrolled scope or asset churn | High | Task IDs, prohibitions, serial MCP calls, reviewable diffs, DoD |
| Experimental UE feature changes | Medium/High | Adapter boundaries and fallback ADRs; no authoritative dependency |
| Final city art is too expensive | High | Compact city, modular kit, PCG dressing, readable stylized realism |
| Inspiration creates IP risk | High | Original title, lore, factions, UI, assets, copy, mechanics expression, and legal review |
| Runtime LLM creates cost/safety/localization problems | Medium | No runtime LLM dependency; authored templates first |
| Solo/small team burden | Critical | Strict milestone gates, placeholder art, reusable definitions, no combat before POC |

---

# 42. Locked decisions

The following are decided for current implementation:

- Unreal Engine 5.8.x.
- Single-player Windows PC first.
- Keyboard/mouse strategy controls first.
- Small, dense city rather than vast open world.
- City management, logistics, politics, infiltration, and story are primary.
- Combat is real-time RTS-style with tactical pause, implemented later.
- Player controls a government-chartered independent defense organization.
- Aliens use infiltration and collaborating/compromised factions.
- Multi-axis faction relationships.
- Evidence and faction-specific beliefs.
- Hybrid citizens: cohorts plus named important people.
- Persistent physical continuity with tiered visual representation.
- C++ authoritative simulation; Blueprints for presentation/content.
- No Actor/UObject per stored item.
- No direct inventory mutation outside transactions.
- No runtime LLM dependency in POC or core simulation.
- Unreal MCP is local development tooling only.
- Living Cargo POC must pass before tactical combat or full city production.

---

# 43. Deferred decisions that do not block the POC

- Final commercial title and branding.
- Exact final city building count.
- Final campaign length.
- Final faction roster and lore.
- Exact visual quality preset/minimum PC specification.
- Ground-only vs air-traffic depth in first release.
- Seamless tactical interiors vs streamed/instanced interior spaces.
- Final research tree.
- Console support.
- Modding SDK.
- Runtime generative dialogue/news experiments.
- Full utility-network depth.
- Exact citizen cohort granularity.
- Final monetization and distribution plan beyond the current premium-game assumption.

No deferred decision permits violating the locked authority model.

---

# 44. Architecture Decision Records

Create:

```text
Docs/ADR/
  0001-authoritative-simulation-and-representation.md
  0002-fixed-step-and-determinism.md
  0003-persistent-id-and-save-schema.md
  0004-road-graph-and-zonegraph-mapping.md
  0005-ue-experimental-feature-policy.md
```

ADR template:

```markdown
# ADR-NNNN: Title

- Status: Proposed | Accepted | Superseded
- Date:
- Decision owners:

## Context

## Decision

## Consequences

## Alternatives considered

## Migration / rollback
```

---

# 45. First AI work order

The first AI agent must implement **only SNT-000 through SNT-006** unless the project already contains equivalent work.

## Objective

Produce a compiling UE 5.8 project foundation with module boundaries, fixed-step simulation shell, stable entity IDs, command acceptance/rejection, and an immutable event ledger.

## Required deliverables

1. Repository/project setup documentation.
2. Module skeleton with documented dependency direction.
3. Automation smoke test.
4. `FSntEntityId` plus tests.
5. Fixed-step integer simulation clock with pause and at least two speeds.
6. Deterministic command queue ordering.
7. Typed event ledger with event, correlation, and causation IDs.
8. Unit tests proving:
   - IDs are unique and serialize.
   - Same command sequence yields same event sequence.
   - Pause prevents time advancement.
   - Speed changes alter tick count but not step ordering.
9. A minimal debug log or panel showing current tick and ledger count.
10. A completion report using Section 32.8.

## Explicit exclusions

- No city art.
- No traffic system.
- No item Actors.
- No production system.
- No tactical combat.
- No marketplace plugins.
- No custom mutating MCP tools.

## Prompt to give the coding agent

```text
Read prd.md in full. Implement work items SNT-000 through SNT-006 only.
Treat Sections 27, 29, 31, 32, 33, and 45 as mandatory engineering constraints.
Inspect the existing project before creating files. Do not upgrade Unreal Engine or add third-party plugins.
Keep authoritative code free of Actor/UObject-per-record assumptions.
After each small C++ batch, compile. Add and run automation tests. Review the source-control diff.
Return the completion report specified in Section 32.8, including all changed files, test commands/results, and any proposed ADR rather than silently changing architecture.
```

---

# 46. Glossary

**Authoritative simulation** — The persistent source of truth for gameplay state.

**Representation** — Actor, Mass entity, mesh, widget, effect, or other view of authoritative state.

**Physical continuity** — The guarantee that an important object has a continuous owner, location, container, route, and history even while abstractly represented.

**Unique item** — Individually persistent object such as a weapon or artifact.

**Cargo lot** — Quantity-based persistent batch that can split/merge with lineage.

**Container** — Capacity-constrained entity that holds items/lots.

**Transfer transaction** — Audited state machine moving contents between locations.

**Shipment** — Cargo plus carrier mission, route, origin, and destination.

**Incident** — Causally linked event set with damage, evidence, attribution, claims, and consequences.

**Ground truth** — What the simulation records as actually occurring.

**Belief** — What a faction/player thinks occurred based on available information.

**Storylet** — Authored conditional story structure that uses valid simulation entities and commands.

**Representation tier** — Level of runtime visual/physics detail for a persistent entity.

**POC** — Living Cargo Proof of Concept described in Sections 35–36.

**MCP** — Model Context Protocol integration used by development agents to interact with Unreal Editor tools.

---

# 47. Official engine references consulted

The architecture should be checked against the UE 5.8 versions of these official Epic resources during implementation:

- Unreal Engine 5.8 Release Notes.
- Unreal MCP in Unreal Editor.
- MassEntity documentation.
- World Partition documentation.
- World Partition Data Layers documentation.
- PCG with World Partition documentation.
- ZoneGraph API/documentation.

Engine documentation describes capabilities; this PRD remains the authority for how the project uses them.

---

# 48. Final product test

The project is succeeding when a player can select a rifle and discover:

- Which factory made it.
- Which component lot enabled it.
- Who paid for it.
- Which crate contained it.
- Which truck carried it.
- Which road disruption delayed it.
- Which faction profited or suffered.
- Which incident changed its route or ownership.
- Where it is now.
- What happens if it is lost, stolen, used, seized as evidence, or destroyed.

And the answer is not a decorative story written after the fact. It is the actual state and history of the living city.
