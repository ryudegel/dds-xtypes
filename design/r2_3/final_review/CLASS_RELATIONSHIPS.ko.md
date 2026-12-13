# R2.3 reviewed selected class relationships
Basis 1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4. 11 management groups; selected conceptual ownership/dispatch links only. Full exact declarations in modules/; arrows are not automatic ownership or ABI proofs. Alias classes refer to reused production classes. No Mermaid renderer or C++ AST run.

## Common

~~~mermaid
classDiagram
class DepthGuard
class OperationBudget
class ValidatedProfile
class SampleProfile
DepthGuard ..> OperationBudget : scoped budget
ValidatedProfile ..> SampleProfile : validated value
~~~

## TypeModel

~~~mermaid
classDiagram
class TypeRef
class TypeArena
class DeclarationMetadata
TypeRef ..> TypeArena : immutable arena pin
DeclarationMetadata ..> TypeArena : arena-bound sidecar
~~~

## TypeBuilder

~~~mermaid
classDiagram
class TypeBuilderCore
class TypeGraphDraft
class TypeArenaBuilder
class TypeArena
TypeBuilderCore ..> TypeGraphDraft : draft edits
TypeGraphDraft ..> TypeArenaBuilder : publication
TypeArenaBuilder ..> TypeArena : freeze
~~~

## DynamicData

~~~mermaid
classDiagram
class NativeData
class StorageState
class LoanLease
class PayloadState
class ConstBoundAccess
class StagedWrite
class DynamicDecoder
NativeData ..> StorageState : root control
LoanLease ..> StorageState : loan control
StorageState ..> PayloadState : owned payload
ConstBoundAccess ..> StorageState : scoped read
StagedWrite ..> NativeData : target authority
DynamicDecoder ..> StagedWrite : private seal
~~~

## TypeObject

~~~mermaid
classDiagram
class VerifiedTypeEvidence
class ObjectGraph
class VerifiedOrdinaryMapping
class TypeInformationRequest
VerifiedTypeEvidence ..> ObjectGraph : immutable proof
VerifiedOrdinaryMapping ..> VerifiedTypeEvidence : complete and minimal
TypeInformationRequest ..> VerifiedOrdinaryMapping : paired description
~~~

## TypeCompatibility

~~~mermaid
classDiagram
class TargetSchema
class WireSchema
class SourceSchema
class TargetEvidence
class VerifiedTypeEvidence
class SourceEvidence
TargetSchema ..> WireSchema : borrowed target
SourceSchema ..> WireSchema : borrowed source
TargetEvidence ..> VerifiedTypeEvidence : borrowed target
SourceEvidence ..> VerifiedTypeEvidence : borrowed source
~~~

## Serialization

~~~mermaid
classDiagram
class SerializationIR
class WireSchema
class KeyProjection
class SizeProof
class BoundKeyHash
class DynamicEncoder
class DynamicDecoder
class ValueLayout
SerializationIR ..> WireSchema : semantic projection
KeyProjection ..> SerializationIR : key projection
SizeProof ..> SerializationIR : size proof
BoundKeyHash ..> KeyProjection : immutable key plan
BoundKeyHash ..> DynamicEncoder : codec
DynamicDecoder ..> ValueLayout : reader layout
~~~

## TypeParser

~~~mermaid
classDiagram
class ExternalTypeSource
class SourceResolver
class ModelDocument
class TypeRef
ExternalTypeSource ..> SourceResolver : injected source
ExternalTypeSource ..> ModelDocument : owning result
ModelDocument ..> TypeRef : published roots
~~~

## LanguageBinding

~~~mermaid
classDiagram
class TraditionalDataReference
class BindingDataReference
class ModernDataDelegate
class NativeData
class LoanLease
class TraditionalFullContext
class FactoryContext
class ModernFullContext
TraditionalDataReference ..> BindingDataReference : common authority
ModernDataDelegate ..> BindingDataReference : common authority
BindingDataReference ..> NativeData : root or loan
BindingDataReference ..> LoanLease : root or loan
TraditionalFullContext ..> FactoryContext : configured owner
ModernFullContext ..> FactoryContext : configured owner
~~~

## TypeDiscovery

~~~mermaid
classDiagram
class TypeRegistry
class TypeLookupStore
class TypeSupport
class EndpointSupportLease
class LookupAdvertisementLease
class LookupClock
TypeRegistry ..> TypeLookupStore : shared store
TypeRegistry ..> TypeSupport : immutable registration pin
EndpointSupportLease ..> LookupAdvertisementLease : evidence pin
EndpointSupportLease ..> TypeSupport : execution pin
TypeLookupStore ..> LookupClock : owned clock
~~~

## TypeSupport

~~~mermaid
classDiagram
class StaticTypeSupport
class TypeSupport
class DynamicTypeSupport
class ParticipantRegistration
class TypeRegistry
class PublicFooTypeSupport
class PublicTypeSupport
class PublicDynamicTypeSupport
class CdrBufferLease
class AttachmentSnapshot
class OwnedSample
TypeSupport <|-- StaticTypeSupport
TypeSupport <|-- DynamicTypeSupport
ParticipantRegistration ..> TypeRegistry : single registry
PublicTypeSupport <|-- PublicFooTypeSupport
PublicFooTypeSupport <|-- PublicDynamicTypeSupport
CdrBufferLease ..> AttachmentSnapshot : immutable snapshot
OwnedSample ..> TypeSupport : binding-scoped sample
~~~
