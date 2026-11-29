"""Common functionality to generate C++ code in the project."""

import logging
from pathlib import Path
from typing import Callable

logging.basicConfig(
    level=logging.INFO,
    format="%(asctime)s [%(levelname)s] %(message)s",
    handlers=[
        logging.FileHandler("debug.log"),
        logging.StreamHandler()
    ]
)

class CodegenTask:
    """A piece of work to be completed which outputs generated code."""

    def __init__(
            self,
            code_generation_callback:Callable[[], list[str]],
            outputs:list[Path],
            inputs:list[Path]=()
            ):
        """Construct with needed fields."""
        # Allow list parameters to be single-element
        if isinstance(outputs, Path):
            outputs = [outputs]
        if isinstance(inputs, Path):
            inputs = [inputs]

        self.callback = code_generation_callback
        self.outputs = [Path("../src/generated") / output for output in outputs]
        self.inputs = inputs
        self.gen_script_file = Path(self.callback.__code__.co_filename)


    def run(self) -> None:
        """Run code generation, or skip if no change needed."""
        last_modified_input_time = max([
            input.stat().st_mtime for input in [*self.inputs, self.gen_script_file, Path(__file__)]])
        skip = all([output.exists() and (output.stat().st_mtime > last_modified_input_time)
                    for output in self.outputs])
        if skip:
            logging.info("Skipped %s", self.gen_script_file.relative_to(Path.cwd()))
        else:
            output_strings = self.callback()
            if isinstance(output_strings, str):
                output_strings = list([output_strings])

            meta_str = self._codegen_meta_info()

            for output_file, output_str in zip(self.outputs, output_strings):
                output_str = meta_str + output_str
                self._write_file(output_file, output_str)

    def _codegen_meta_info(self) -> str:
        """Return a string representing C++ comment meta data."""

        info_str = (
            "// CODEGEN FILE\n"
            "\n"
            "/*\n"
            "    This file is automatically written during the build process.\n"
            "\n"
            f"       Generation Script: {self.gen_script_file.name}\n"
        )

        if len(self.inputs) == 1:
            info_str += f"           Scanned Input: {self.inputs[0]}\n"
        elif len(self.inputs) > 1:
            info_str += "           Scanned Inputs:\n"
            for input_file in self.inputs:
                info_str += f"               {input_file}\n"

        info_str += '*/\n\n'

        return info_str

    @staticmethod
    def _write_file(file_path: Path, contents_str: str):
        """Write the contents to a file."""
        file_path.parent.mkdir(exist_ok=True, parents=True)
        file_path.write_text(contents_str, encoding="utf-8")
        logging.info("Wrote %s", file_path)
