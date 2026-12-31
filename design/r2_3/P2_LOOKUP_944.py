"""Instrument only local copies of the wire codec and its regression driver."""
from pathlib import Path
import sys
source=Path('adapters/dds_cdr')
out=Path(sys.argv[1])
out.mkdir(parents=True,exist_ok=True)
wire=(source/'TypeObjectWire.cpp').read_text()
for index,entry in enumerate(('CompleteXcdr2Wire::decode_ordinary_evidence_impl','MinimalXcdr2Wire::decode_ordinary_evidence_impl',
                              'CompleteXcdr2Wire::decode_wire_object','MinimalXcdr2Wire::decode_wire_object')):
    assert wire.count(entry+'(')==1
    start=wire.index('{',wire.index(entry+'('))+1
    wire=wire[:start]+f'\n        ++p2_counts[{index}];'+wire[start:]
(out/'trace_wire.cpp').write_text('thread_local unsigned p2_counts[4]{};\n'+wire)
test=(source/'complete_xcdr2_test.cpp').read_text()
before='                d::OperationBudget repeated('
after='                const auto current_schema=remote->schema();'
assert test.count(before)==test.count(after)==1
test=test.replace(before,'                for(auto& count:p2_counts)count=0;\n'+before)
test=test.replace(after,'''                std::fprintf(stderr,"snapshot %u %u %u %u\\n",p2_counts[0],p2_counts[1],p2_counts[2],p2_counts[3]);
                check(p2_counts[0]==1 && p2_counts[1]==1 && p2_counts[2]==1 && !p2_counts[3]);
'''+after)
(out/'trace_test.cpp').write_text('#include <cstdio>\nextern thread_local unsigned p2_counts[4];\n'+test)
