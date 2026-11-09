import struct
import unittest
from tools.cmp import read_cmp, reconstruct_links


def fixture(args=(), node_blob=b''):
    header=bytes(44);global_record=bytearray(28);struct.pack_into('<I',global_record,12,1)
    node=bytearray(32);struct.pack_into('<H',node,8,42);struct.pack_into('<I',node,16,len(args))
    if node_blob:node[10]=0x88;struct.pack_into('<I',node,12,len(node_blob))
    return header+global_record+node+node_blob+b''.join(args)


def argument(kind=4, flags=0, extra12=b'', extra4=b'', special=b''):
    a=bytearray(32);a[0]=kind;a[1]=flags
    struct.pack_into('<I',a,12,len(extra12));struct.pack_into('<I',a,4,len(extra4))
    if kind==32:struct.pack_into('<I',a,16,len(special)//6)
    if kind==18:struct.pack_into('<H',a,10,8)
    return a+extra12+extra4+special


class CmpTests(unittest.TestCase):
    def test_program_visitor_and_structural_links(self):
        visited=[]
        read_cmp(fixture([argument()],b'payload'),lambda offset,nodes:visited.append((offset,nodes)))
        self.assertEqual(visited[0][0],72)
        self.assertEqual(len(visited[0][1]),1)
        self.assertEqual(reconstruct_links(visited[0][1]),[(None,None,None)])
        nodes=[bytearray(32) for _ in range(4)]
        nodes[0][0]=1;nodes[0][3]=255
        nodes[1][0]=2;nodes[2][0]=1;nodes[2][1]=2;nodes[3][0]=255
        self.assertEqual(reconstruct_links(nodes)[0],(1,2,3))
        with self.assertRaises(ValueError):reconstruct_links([bytes(31)])
        nodes[0][20]=1
        with self.assertRaises(ValueError):reconstruct_links(nodes)

    def test_empty_layout(self):
        r=read_cmp(bytes(72));self.assertEqual(r['end'],72);self.assertEqual(r['command_nodes'],0)

    def test_variable_command_payloads(self):
        data=fixture([argument(),argument(4,255,b'abc',b'de'),argument(4,0x88,b'x'),
                      argument(32,special=bytes(12)),argument(18,special=bytes(24)),
                      argument(27,special=bytes(24)),argument(78,special=bytes(24))],b'node')
        r=read_cmp(data)
        self.assertEqual(r['command_nodes'],1);self.assertEqual(r['argument_nodes'],7)
        self.assertEqual(r['command_word_at_8'],{42:1})
        for n in range(len(data)):
            with self.assertRaises(ValueError):read_cmp(data[:n])
        with self.assertRaises(ValueError):read_cmp(data+b'junk')

    def test_global_vector_storage(self):
        global_record=bytearray(28);struct.pack_into('<I',global_record,4,2)
        variables=bytearray(16);variables[2]=2;variables[10]=5
        data=bytes(44)+global_record+variables+bytes(24)
        self.assertEqual(read_cmp(data)['end'],len(data))
        with self.assertRaises(ValueError):read_cmp(data[:-1])

    def test_hostile_counts(self):
        data=bytearray(72);struct.pack_into('<I',data,0,0xffffffff)
        with self.assertRaises(ValueError):read_cmp(data)

    def test_all_sections_and_nested_records(self):
        header=struct.pack('<11I',1,1,1,1,1,1,2,1,3,1,2)
        record3=bytearray(542);struct.pack_into('<I',record3,0,3)
        record4=bytearray(52)
        for offset,value in [(32,1),(40,2),(44,1)]:struct.pack_into('<I',record4,offset,value)
        child=struct.pack('<I',2)+bytes(24)
        record5=bytearray(28);struct.pack_into('<H',record5,14,1)
        struct.pack_into('<I',record5,20,1)
        variable=bytes([0,0,2,0,0,0,0,0])+bytes(12)
        record6=bytearray(28);struct.pack_into('<I',record6,0,1)
        struct.pack_into('<I',record6,12,1)
        # Inactive record: its count must not cause a program read.
        inactive=bytearray(28);struct.pack_into('<I',inactive,12,0xffffffff)
        data=(header+bytes(264+516+103)+record3+b'abc'+record4+bytes(36)
              +child+b'xy'+bytes(4)+record5+variable+bytes(32)
              +record6+bytes(32)+inactive+bytes(28)+bytes(256)+b'abc'
              +struct.pack('<II',3,0)+b'xyz'+b'zz')
        result=read_cmp(data)
        self.assertEqual(result['end'],len(data))
        self.assertEqual(result['command_nodes'],2)
        self.assertEqual(result['sections'][4]['size'],122)
        for n in range(len(data)):
            with self.assertRaises(ValueError):read_cmp(data[:n])
        data=bytearray(fixture());struct.pack_into('<I',data,72+16,0xffffffff)
        with self.assertRaises(ValueError):read_cmp(data)
