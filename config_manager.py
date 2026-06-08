import os
import sys
import zipfile
import xml.etree.ElementTree as ET
import json
from dotenv import load_dotenv

# Define paths relative to this script
SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
DOCX_PATH = os.path.join(SCRIPT_DIR, "config_keys.docx")

def create_docx():
    load_dotenv() # Load environment variables from .env file
    content_types = """<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">
  <Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>
  <Default Extension="xml" ContentType="application/xml"/>
  <Override PartName="/word/document.xml" ContentType="application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml"/>
</Types>"""

    rels = """<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">
  <Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument" Target="word/document.xml"/>
</Relationships>"""

    # Populate the docx with placeholder configurations
    document_xml = """<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<w:document xmlns:w="http://schemas.openxmlformats.org/wordprocessingml/2006/main">
  <w:body>
    <w:p>
      <w:r><w:t>EcoCycleApp API Keys &amp; Credentials Configuration</w:t></w:r>
    </w:p>
    <w:p>
      <w:r><w:t>==============================================</w:t></w:r>
    </w:p>
    <w:p>
      <w:r><w:t># API keys for AI Modules</w:t></w:r>
    </w:p>
    <w:p>
      <w:r><w:t>GEMINI_API_KEY: METTRE_ICI_VOTRE_CLE_GEMINI</w:t></w:r>
    </w:p>
    <w:p>
      <w:r><w:t>OPENROUTER_API_KEY: METTRE_ICI_VOTRE_CLE_OPENROUTER</w:t></w:r>
    </w:p>
    <w:p>
      <w:r><w:t></w:t></w:r>
    </w:p>
    <w:p>
      <w:r><w:t># SMTP Client Credentials (smtp.cpp)</w:t></w:r>
    </w:p>
    <w:p>
      <w:r><w:t>SMTP_EMAIL: votre_adresse_smtp@gmail.com</w:t></w:r>
    </w:p>
    <w:p>
      <w:r><w:t>SMTP_PASSWORD: votre_mot_de_passe_app_16_caracteres</w:t></w:r>
    </w:p>
    <w:p>
      <w:r><w:t></w:t></w:r>
    </w:p>
    <w:p>
      <w:r><w:t># SMTP Client Credentials (emailcontrat.cpp)</w:t></w:r>
    </w:p>
    <w:p>
      <w:r><w:t>EMAIL_CONTRAT_FROM: votre_adresse_gmail@gmail.com</w:t></w:r>
    </w:p>
    <w:p>
      <w:r><w:t>EMAIL_CONTRAT_PASSWORD: votre_mot_de_passe_app_contrat</w:t></w:r>
    </w:p>
    <w:p>
      <w:r><w:t></w:t></w:r>
    </w:p>
    <w:p>
      <w:r><w:t># Twilio SMS Credentials (client.cpp)</w:t></w:r>
    </w:p>
    <w:p>
      <w:r><w:t>TWILIO_ACCOUNT_SID: METTRE_ICI_VOTRE_TWILIO_SID</w:t></w:r>
    </w:p>
    <w:p>
      <w:r><w:t>TWILIO_AUTH_TOKEN: METTRE_ICI_VOTRE_TWILIO_AUTH_TOKEN</w:t></w:r>
    </w:p>
    <w:p>
      <w:r><w:t>TWILIO_FROM_NUMBER: +1234567890</w:t></w:r>
    </w:p>
    <w:p>
      <w:r><w:t></w:t></w:r>
    </w:p>
    <w:p>
      <w:r><w:t># Oracle Database Credentials</w:t></w:r>
    </w:p>
    <w:p>
      <w:r><w:t>ORACLE_DB_CONN: DRIVER={Oracle in XE};DBQ=XE;UID=VOTRE_UTILISATEUR;PWD=VOTRE_MOT_DE_PASSE;</w:t></w:r>
    </w:p>
  </w:body>
</w:document>"""

    try:
        with zipfile.ZipFile(DOCX_PATH, 'w') as docx:
            docx.writestr('[Content_Types].xml', content_types)
            docx.writestr('_rels/.rels', rels)
            docx.writestr('word/document.xml', document_xml)
        print(f"SUCCESS: Created config_keys.docx at {DOCX_PATH}")
    except Exception as e:
        print(f"ERROR: Failed to create docx: {e}", file=sys.stderr)
        sys.exit(1)

def extract_keys():
    if not os.path.exists(DOCX_PATH):
        # Automatically generate if missing to prevent bootstrap failure
        create_docx()

    try:
        with zipfile.ZipFile(DOCX_PATH, 'r') as docx:
            xml_content = docx.read('word/document.xml')
            root = ET.fromstring(xml_content)
            
            ns = {'w': 'http://schemas.openxmlformats.org/wordprocessingml/2006/main'}
            keys = {}
            
            # Find all paragraph elements and extract text robustly
            for paragraph in root.findall('.//w:p', ns):
                text_elems = paragraph.findall('.//w:t', ns)
                p_text = "".join(t.text for t in text_elems if t.text).strip()
                
                if not p_text or p_text.startswith('#') or p_text.startswith('='):
                    continue
                
                if ':' in p_text:
                    k, v = p_text.split(':', 1)
                    keys[k.strip()] = v.strip()
                elif '=' in p_text:
                    k, v = p_text.split('=', 1)
                    keys[k.strip()] = v.strip()
            return keys
    except Exception as e:
        print(f"ERROR: Failed to read docx: {e}", file=sys.stderr)
        sys.exit(1)

if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1] == "get_json":
        keys = extract_keys()
        print(json.dumps(keys, indent=2))
    else:
        # Default action is to generate/regenerate the DOCX file
        create_docx()
